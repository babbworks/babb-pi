#include "logbook.h"
#include <string.h>

/* A time from an earlier boot with no anchor: ordered, but not placeable. */
#define UNKNOWN_BASE (INT64_MIN / 4)

const lb_opening LB_OPENING[] = {
    {T_BOUNDARY, G_IN, "SELF"},  {T_BOARD, G_IN, "TQT"},
    {T_WORK, G_IS, "WORK"},      {T_TEACH, G_IS, "TEACH"},
    {T_LEARN, G_IS, "LEARN"},    {T_RELATED, G_IS, "RELATED"},
    {T_TRAVEL, G_IS, "TRAVEL"},  {T_UNIT, G_IS, "HOURS"},
    {T_ACTIONS, G_MAY, "ALL"},   {T_EXPIRY, G_MAY, "NOEND"},
    {T_PURPOSE, G_TO, "OWNTIME"},{T_REASON, G_TO, "SERVES"},
    {T_HORIZON, G_TO, "REVIEW"}, {T_REVIEW, G_TO, "1YEAR"},
    {T_PACE, G_TO, "SLOW"},      {T_SUSPEND, G_TO, "HOLDING"},
    {T_OPENED, G_TO, "OPEN"},
};
const int LB_OPENING_N = sizeof LB_OPENING / sizeof LB_OPENING[0];

static const uint8_t CLS[K_COUNT] = { BABB_WORK, BABB_TEACH, BABB_LEARN,
                                      BABB_RELATED, BABB_TRAVEL };

static plain_kind kind_of(uint8_t cls) {
    for (int k = 0; k < K_COUNT; k++)
        if (CLS[k] == cls) return (plain_kind)k;
    return K_WORK;
}

void lb_init(logbook *l, uint32_t boot_id, babb_storage storage) {
    memset(l, 0, sizeof *l);
    babb_init(&l->core, boot_id, storage);
}

_Static_assert(BABB_MAX_MARKS <= 65536, "positions are 16 bit");

/* Entries are appended with rising seq, so one is found by halving. */
static long at_seq(const logbook *l, uint32_t seq) {
    size_t lo = 0, hi = l->core.n_marks;
    while (lo < hi) {
        size_t mid = (lo + hi) / 2;
        if (l->core.marks[mid].seq < seq) lo = mid + 1;
        else hi = mid;
    }
    return lo < l->core.n_marks && l->core.marks[lo].seq == seq ? (long)lo : -1;
}

static void index_new(const logbook *cl) {
    logbook *l = (logbook *)cl; /* a cache; the log itself is not changed */
    for (; l->indexed < l->core.n_marks; l->indexed++) {
        const babb_mark *m = &l->core.marks[l->indexed];
        if (m->phase == BABB_ANCHOR) l->anchor_at[l->n_anchor++] = (uint16_t)l->indexed;
        else if (m->phase == BABB_FACET && m->cite) {
            const babb_mark *said = lb_report_of(l, m);
            if (said && said->assoc[0]) l->fix_at[l->n_fix++] = (uint16_t)l->indexed;
        }
    }
}

/* Power-ups are numbered upward, so their anchors are in order too. */
static const babb_mark *anchor_of(const logbook *l, uint32_t boot) {
    index_new(l);
    size_t lo = 0, hi = l->n_anchor;
    while (lo < hi) { /* first anchor of a later power-up */
        size_t mid = (lo + hi) / 2;
        if (l->core.marks[l->anchor_at[mid]].boot_id <= boot) lo = mid + 1;
        else hi = mid;
    }
    if (!lo) return NULL;
    const babb_mark *a = &l->core.marks[l->anchor_at[lo - 1]];
    return a->boot_id == boot ? a : NULL;
}

/* Wall time an anchor declares for its own click, in ms. */
static int64_t declared(const babb_mark *a) {
    return (int64_t)a->wall_epoch_min * 60000 + a->provided_min;
}

int64_t lb_when(const logbook *l, const babb_mark *m) {
    if (m->boot_id == l->core.boot_id) return (int64_t)m->tick_occ;
    const babb_mark *then = anchor_of(l, m->boot_id);
    const babb_mark *now = anchor_of(l, l->core.boot_id);
    if (!then || !now) return UNKNOWN_BASE + (int64_t)m->seq;
    int64_t utc_ms = declared(then) + ((int64_t)m->tick_occ - (int64_t)then->tick_occ);
    return (int64_t)now->tick_occ + utc_ms - declared(now);
}

static int statement(const babb_mark *m) {
    return m->phase == BABB_FACET && m->stratum == BABB_REPORTED && !m->cite;
}

const babb_mark *lb_report_of(const logbook *l, const babb_mark *m) {
    if (m->stratum != BABB_ENACTED || !m->cite) return NULL;
    long i = at_seq(l, m->cite);
    return i >= 0 && statement(&l->core.marks[i]) ? &l->core.marks[i] : NULL;
}

const babb_mark *lb_fix_of(const logbook *l, uint32_t key, char field) {
    index_new(l);
    for (size_t i = l->n_fix; i-- > 0;) {
        const babb_mark *m = &l->core.marks[l->fix_at[i]];
        if (m->instance != key) continue;
        const babb_mark *said = lb_report_of(l, m);
        if (said && said->assoc[0] == field) return m;
    }
    return NULL;
}

uint8_t lb_class_of(plain_kind k) { return CLS[k]; }

plain_kind lb_kind(const logbook *l, const babb_mark *begin) {
    const babb_mark *fix = lb_fix_of(l, begin->instance, 'K');
    return kind_of(fix ? lb_report_of(l, fix)->cls : begin->cls);
}

/* Entries written before this form carry the told time on the reported mark
 * itself; they are read as they are. */
int lb_read(const logbook *l, const babb_mark *m, int64_t *t, int *told) {
    if (m->phase == BABB_SESSION || m->phase == BABB_ANCHOR || statement(m)) return 0;
    if (m->phase == BABB_FACET && (!strcmp(m->assoc, LB_STILL) || !strcmp(m->assoc, LB_REST)
                                   || !strcmp(m->assoc, LB_BREAK)))
        return 0;
    const babb_mark *r = lb_report_of(l, m);
    int at_pause = r && !strcmp(r->assoc, LB_AT_PAUSE);
    if (r && r->assoc[0] && !at_pause) return 0; /* a correction: read through its punch */
    char field = m->phase == BABB_BEGIN ? 'S'
                 : m->phase == BABB_END || m->phase == BABB_DISPOSITION ? 'E' : 0;
    const babb_mark *fix = field ? lb_fix_of(l, m->instance, field) : NULL;
    if (fix) {
        const babb_mark *said = lb_report_of(l, fix);
        int64_t off = (int64_t)said->provided_min * 60000;
        *told = 1;
        *t = lb_when(l, m) + (said->assoc[1] == '-' ? -off : off);
        return 1;
    }
    if (at_pause)
        for (long i = at_seq(l, m->seq); i-- > 0;) {
            const babb_mark *p = &l->core.marks[i];
            if (p->instance == m->instance && p->phase == BABB_SUSPEND) {
                int was_told;
                *told = 1;
                return lb_read(l, p, t, &was_told);
            }
        }
    const babb_mark *src = r ? r : m;
    *told = src->stratum == BABB_REPORTED;
    *t = lb_when(l, src) - (*told ? (int64_t)src->provided_min * 60000 : 0);
    return 1;
}

void lb_fold(logbook *l) {
    plain *p = &l->p, keep = *p;
    memset(p, 0, sizeof *p);
    p->kind = keep.kind; p->chosen = keep.chosen; p->held = keep.held;
    p->keep_kind = keep.keep_kind;
    l->instance = l->begin_seq = 0;
    for (size_t i = 0; i < l->core.n_marks; i++) {
        const babb_mark *m = &l->core.marks[i];
        int64_t t;
        int told;
        if (!lb_read(l, m, &t, &told)) continue;
        if (m->phase == BABB_BEGIN) {
            if (p->ended) { p->floor_ms = p->end_ms; p->has_floor = 1; }
            p->ended = 0; p->end_told = 0;
            p->state = ST_IN;
            p->start_ms = p->last_ms = t; p->start_told = told;
            l->instance = m->instance; l->begin_seq = m->seq;
            p->kind = lb_kind(l, m);
        } else if (m->phase == BABB_SUSPEND) {
            p->state = ST_PAUSED; p->pause_ms = p->last_ms = t;
        } else if (m->phase == BABB_RESUME) {
            p->state = ST_IN; p->last_ms = t;
        } else if (m->phase == BABB_END || m->phase == BABB_DISPOSITION) {
            p->state = ST_OUT; p->end_ms = t; p->end_told = told; p->ended = 1;
            l->instance = 0;
        } else if (m->phase == BABB_FACET) {
            const babb_mark *r = lb_report_of(l, m);
            const babb_mark *fix = lb_fix_of(l, m->instance, 'S');
            if (!r && m->cite != l->begin_seq) continue;
            if (fix && fix->seq > m->seq) continue; /* corrected since */
            int64_t back = (int64_t)(r ? r : m)->provided_min * 60000;
            if (p->last_ms == p->start_ms) p->last_ms -= back;
            p->start_ms -= back; p->start_told = 1;
        }
    }
}

static int has_term(const logbook *l, uint32_t id) {
    for (size_t i = 0; i < l->core.n_marks; i++) {
        const babb_mark *m = &l->core.marks[i];
        if (m->phase == BABB_SESSION && m->provided_min == LB_SESSION_TERM && m->cite == id)
            return 1;
    }
    return 0;
}

static int born(const logbook *l) {
    for (size_t i = 0; i < l->core.n_marks; i++)
        if (l->core.marks[i].phase == BABB_SESSION
            && l->core.marks[i].provided_min == BABB_SESSION_GENESIS)
            return 1;
    return 0;
}

lb_stage lb_stage_of(const logbook *l) {
    return !born(l) ? LB_EMPTY : has_term(l, T_OPENED) ? LB_READY : LB_OPENING_NOW;
}

const char *lb_owner(const logbook *l) {
    for (size_t i = 0; i < l->core.n_marks; i++)
        if (l->core.marks[i].phase == BABB_SESSION
            && l->core.marks[i].provided_min == BABB_SESSION_GENESIS)
            return l->core.marks[i].assoc;
    return "";
}

int lb_put(logbook *l, babb_lane lane, const babb_mark *m, uint64_t now) {
    if (babb_submit_at(&l->core, lane, m, now)) return -1;
    return babb_pump(&l->core, now) == 1 ? 0 : -1;
}

static babb_mark blank(babb_phase phase, uint64_t now) {
    babb_mark m;
    memset(&m, 0, sizeof m);
    m.phase = (uint8_t)phase; m.stratum = BABB_ENACTED; m.tick_occ = now;
    return m;
}

static int session(logbook *l, uint16_t act, uint32_t term, const char *text,
                   uint64_t now) {
    babb_mark m = blank(BABB_SESSION, now);
    m.provided_min = act; m.cite = term;
    strncpy(m.assoc, text, sizeof m.assoc - 1);
    return lb_put(l, LANE_DISPOSITION, &m, now);
}

int lb_genesis(logbook *l, const char *owner, uint64_t now) {
    if (l->core.n_marks || !owner[0]) return -1; /* birth once, and named */
    return session(l, BABB_SESSION_GENESIS, 0, owner, now);
}

static const lb_opening *next_term(const logbook *l) {
    if (born(l))
        for (int i = 0; i < LB_OPENING_N; i++)
            if (!has_term(l, LB_OPENING[i].id)) return &LB_OPENING[i];
    return NULL;
}

int lb_next_group(const logbook *l) {
    const lb_opening *t = next_term(l);
    return t ? t->group : 0;
}

int lb_open_next(logbook *l, uint64_t now) {
    const lb_opening *t = next_term(l);
    if (!t) return born(l) ? 0 : -1;
    return session(l, LB_SESSION_TERM, t->id, t->value, now) ? -1 : t->group;
}

int lb_anchor(logbook *l, uint32_t utc_min, int tz_min, uint64_t now, uint32_t into_ms) {
    if (lb_stage_of(l) == LB_EMPTY) return -1; /* genesis comes first */
    babb_mark m = blank(BABB_ANCHOR, now);
    m.provided_min = (uint16_t)into_ms; /* on an ANCHOR: ms into its minute */
    m.wall_epoch_min = utc_min; m.tz_offset_min = (int16_t)tz_min;
    if (lb_put(l, LANE_ANCHOR, &m, now)) return -1;
    lb_fold(l);
    return 0;
}

/* Write what the trial run of the plain logic said should happen. */
static int write_intent(logbook *l, const plain *trial, int minutes, uint64_t now) {
    const plain_mark *want = &trial->marks[0];
    int wrote = -1;
    if (!want->told) {
        switch (want->verb) {
        case M_IN:
            wrote = babb_punch_begin(&l->core, (babb_class)CLS[want->kind], now, now) ? 0 : -1;
            break;
        case M_OUT: wrote = babb_punch_end(&l->core, l->instance, now, now); break;
        case M_PAUSE: wrote = babb_suspend(&l->core, l->instance, now, now); break;
        case M_RESUME: wrote = babb_resume(&l->core, l->instance, now, now); break;
        default: break;
        }
    } else {
        /* say it (reported), then confirm it (enacted, citing what was said).
         * A statement left alone by a power cut changes nothing. */
        babb_phase ph = want->verb == M_IN ? BABB_BEGIN
                        : want->verb == M_OUT ? BABB_END : BABB_FACET;
        uint32_t key = ph == BABB_BEGIN ? l->core.next_instance++ : l->instance;
        if (l->core.n_marks + 2 > BABB_MAX_MARKS) return -1;
        babb_mark said = blank(BABB_FACET, now);
        said.stratum = BABB_REPORTED; said.provided_min = (uint16_t)minutes;
        said.cls = CLS[want->kind]; said.instance = key;
        if (lb_put(l, LANE_DISPOSITION, &said, now)) return -1;
        babb_mark ok = blank(ph, now);
        ok.cls = said.cls; ok.instance = key;
        ok.cite = l->core.marks[l->core.n_marks - 1].seq;
        wrote = lb_put(l, LANE_BOUNDARY, &ok, now);
    }
    return wrote;
}

static int commit(logbook *l, plain *trial, int minutes, uint64_t now) {
    if (trial->count && write_intent(l, trial, minutes, now)) return -1;
    int wrote = trial->count != 0;
    l->p.kind = trial->kind; l->p.chosen = trial->chosen; l->p.held = trial->held;
    if (wrote) lb_fold(l);
    return wrote;
}

int lb_press(logbook *l, plain_event ev, uint64_t now) {
    plain trial = l->p;
    trial.count = 0;
    plain_press(&trial, ev, (int64_t)now);
    return commit(l, &trial, 0, now);
}

int lb_tell(logbook *l, plain_end end, int minutes, uint64_t now) {
    plain trial = l->p;
    trial.count = 0;
    if (!plain_tell(&trial, end, minutes, (int64_t)now)) return 0;
    return commit(l, &trial, minutes, now);
}

int lb_clock(const logbook *l, int64_t ms) {
    const babb_mark *a = anchor_of(l, l->core.boot_id);
    if (!a || LB_UNKNOWN(ms)) return -1;
    int64_t utc_ms = declared(a) + (ms - (int64_t)a->tick_occ);
    int64_t local = utc_ms / 60000 + a->tz_offset_min;
    return (int)(((local % 1440) + 1440) % 1440);
}
