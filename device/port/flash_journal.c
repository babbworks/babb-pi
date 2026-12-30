#include "flash_journal.h"
#include <string.h>

static size_t next_sector(const babb_journal_flash *j, size_t off)
{
    size_t s = j->dev.sector ? j->dev.sector : 4096;
    size_t n = ((off / s) + 1) * s;
    return n < j->dev.size ? n : j->dev.size;
}

typedef struct {
    size_t append_off;
    uint32_t chain;
    unsigned stubs, marks, gaps;
    size_t torn_bytes;
    uint32_t max_seq;
} scan_stats;

/* Read and validate one record at off. 0 = valid, 1 = erased
 * (all 0xFF header), -1 = torn/corrupt/foreign/unreadable. */
static int read_record(babb_journal_flash *j, size_t off, uint32_t chain,
                       uint8_t *type, uint32_t *seq, babb_mark *mark,
                       size_t *len, uint32_t *new_chain)
{
    uint8_t buf[BJ_MARK_REC];
    size_t avail, i;
    if (off >= j->dev.size) return -1;
    avail = j->dev.size - off;
    if (avail > sizeof buf) avail = sizeof buf;
    if (j->dev.read(j->dev.ctx, off, buf, avail)) return -1;
    for (i = 0; i < avail && i < BJ_HDR; i++)
        if (buf[i] != 0xFF) break;
    if (i == (avail < BJ_HDR ? avail : BJ_HDR)) return 1; /* erased */
    if (bj_decode_record(buf, avail, chain, type, seq, mark, len,
                         new_chain))
        return -1;
    return 0;
}

/* After a torn/erased stretch, appends resume at a sector
 * boundary. Find the first boundary > off holding a record that
 * validates against chain; 0 if none (genuine tail). A corrupt
 * record's successors chain through it, so they cannot validate
 * here -- corruption still stops recovery. */
static size_t find_resume(babb_journal_flash *j, size_t off, uint32_t chain)
{
    size_t s = next_sector(j, off);
    while (s < j->dev.size) {
        uint8_t type; uint32_t seq, nc; size_t len;
        if (read_record(j, s, chain, &type, &seq, 0, &len, &nc) == 0)
            return s;
        s = next_sector(j, s);
    }
    return 0;
}

typedef int (*mark_chain_cb)(void *ctx, const babb_mark *m, uint32_t chain);
static int scan(babb_journal_flash *j, mark_chain_cb cb, void *ctx,
                scan_stats *st, unsigned *delivered)
{
    size_t off = 0;
    uint32_t pending_stub = 0;
    memset(st, 0, sizeof *st);
    if (delivered) *delivered = 0;
    if (!j->dev.read || j->dev.size == 0) return -1;
    for (;;) {
        uint8_t type; uint32_t seq, nc; size_t len; babb_mark m;
        int r = read_record(j, off, st->chain, &type, &seq, &m, &len, &nc);
        if (r != 0) {
            size_t resume = find_resume(j, off, st->chain);
            if (resume) { /* sector skip after torn tail: keep going */
                st->torn_bytes += resume - off;
                off = resume;
                continue;
            }
            /* Genuine tail. Erased: append here. Torn: never
             * overwrite programmed bits; skip to next sector. */
            st->append_off = (r == 1) ? off : next_sector(j, off);
            if (r != 1) st->torn_bytes += st->append_off - off;
            break;
        }
        if (seq > st->max_seq) st->max_seq = seq;
        if (type == 1) {
            if (pending_stub) st->gaps++; /* previous stub lost its mark */
            pending_stub = seq;
            st->stubs++;
        } else {
            if (pending_stub == seq) pending_stub = 0;
            else if (pending_stub) { st->gaps++; pending_stub = 0; }
            st->marks++;
            if (cb) {
                if (delivered) (*delivered)++;
                if (cb(ctx, &m, nc)) { /* caller stopped: stats partial */
                    st->append_off = off + len;
                    st->chain = nc;
                    return 0;
                }
            }
        }
        st->chain = nc;
        off += len;
        if (off >= j->dev.size) { st->append_off = j->dev.size; break; }
    }
    if (pending_stub) st->gaps++;
    return 0;
}

void bjf_init(babb_journal_flash *j, bj_flash_dev dev)
{
    memset(j, 0, sizeof *j);
    j->dev = dev;
}

int bjf_recover(babb_journal_flash *j)
{
    scan_stats st;
    j->ready = 0;
    if (scan(j, 0, 0, &st, 0)) return -1;
    j->append_off = st.append_off;
    j->chain = st.chain;
    j->stubs = st.stubs; j->marks = st.marks; j->gaps = st.gaps;
    j->torn_bytes = st.torn_bytes;
    j->max_seq = st.max_seq;
    j->ready = 1;
    return (int)j->marks;
}

static int append_bytes(babb_journal_flash *j, const uint8_t *buf,
                        size_t len, uint32_t new_chain)
{
    uint8_t back[BJ_MARK_REC];
    if (!j->ready) return -1;
    if (j->append_off + len > j->dev.size) return -1; /* refuse, no wrap */
    if (j->dev.write(j->dev.ctx, j->append_off, buf, len) ||
        j->dev.read(j->dev.ctx, j->append_off, back, len) ||
        memcmp(buf, back, len)) {
        /* Partial program: poison the rest of this sector rather
         * than ever rewriting programmed bits. Chain unchanged;
         * recovery will sector-skip the torn record. */
        size_t skip = next_sector(j, j->append_off);
        j->torn_bytes += skip - j->append_off;
        j->append_off = skip;
        return -1;
    }
    j->append_off += len;
    j->chain = new_chain;
    return 0;
}

int bjf_write_stub(void *ctx, uint32_t seq, uint64_t tick, uint32_t boot)
{
    babb_journal_flash *j = ctx;
    uint8_t buf[BJ_STUB_REC]; uint32_t nc; size_t len;
    len = bj_encode_stub(buf, sizeof buf, seq, tick, boot, j->chain, &nc);
    if (!len || append_bytes(j, buf, len, nc)) return -1;
    j->stubs++;
    if (seq > j->max_seq) j->max_seq = seq;
    return 0;
}

int bjf_write_mark(void *ctx, const babb_mark *m)
{
    babb_journal_flash *j = ctx;
    uint8_t buf[BJ_MARK_REC]; uint32_t nc; size_t len;
    len = bj_encode_mark(buf, sizeof buf, m, j->chain, &nc);
    if (!len || append_bytes(j, buf, len, nc)) {
        j->gaps++; /* stub stands: typed gap, seq never reused */
        return -1;
    }
    j->marks++;
    if (m->seq > j->max_seq) j->max_seq = m->seq;
    return 0;
}

babb_storage bjf_storage(babb_journal_flash *j)
{
    babb_storage s;
    s.ctx = j; s.write_stub = bjf_write_stub; s.write_mark = bjf_write_mark;
    return s;
}

typedef struct { bjf_mark_cb cb; void *ctx; } replay_wrap;
static int replay_one(void *ctx, const babb_mark *m, uint32_t chain)
{
    replay_wrap *w = ctx; (void)chain;
    return w->cb ? w->cb(w->ctx, m) : 0;
}
unsigned bjf_replay(babb_journal_flash *j, bjf_mark_cb cb, void *ctx)
{
    scan_stats st; unsigned delivered = 0;
    replay_wrap w; w.cb = cb; w.ctx = ctx;
    if (!j->ready || scan(j, replay_one, &w, &st, &delivered)) return 0;
    return delivered;
}

typedef struct { bjf_write_cb wr; void *ctx; int bytes; int failed; } exp_ctx;
static int export_one(void *ctx, const babb_mark *m, uint32_t chain)
{
    exp_ctx *e = ctx;
    char line[256];
    int n = bj_format_mark_jsonl_chain(m, chain, line, sizeof line);
    if (n < 0 || e->wr(e->ctx, line, (unsigned)n)) { e->failed = 1; return 1; }
    e->bytes += n;
    return 0;
}

int bjf_export_jsonl(babb_journal_flash *j, bjf_write_cb wr, void *ctx)
{
    exp_ctx e; scan_stats st;
    e.wr = wr; e.ctx = ctx; e.bytes = 0; e.failed = 0;
    if (!j->ready || scan(j, export_one, &e, &st, 0)) return -1;
    return e.failed ? -1 : e.bytes;
}

size_t bjf_free(const babb_journal_flash *j)
{
    return j->dev.size > j->append_off ? j->dev.size - j->append_off : 0;
}

unsigned bjf_capacity_marks(const babb_journal_flash *j)
{
    return (unsigned)(bjf_free(j) / (BJ_STUB_REC + BJ_MARK_REC));
}

int bjf_format(babb_journal_flash *j)
{
    if (!j->dev.erase || j->dev.size == 0) return -1;
    if (j->dev.erase(j->dev.ctx, 0, j->dev.size)) return -1;
    j->append_off = 0; j->chain = 0;
    j->stubs = j->marks = j->gaps = 0;
    j->torn_bytes = 0; j->max_seq = 0;
    j->ready = 1;
    return 0;
}
