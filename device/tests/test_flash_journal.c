/* Host tests for streaming flash journal backend: mock NOR device
 * (erased 0xFF, programming only clears bits, sector erase),
 * torn-write fault injection, recovery sector-skip, corruption,
 * capacity refusal, core replay + app restore + cross-boot fold. */
#include <stdio.h>
#include <string.h>
#include "../core/babb.h"
#include "../port/journal.h"
#include "../port/flash_journal.h"
#include "../port/app.h"

static int checks, failures;
#define CHECK(cond, name) do { checks++; \
    if (!(cond)) { failures++; printf("FAIL %s (line %d)\n", name, __LINE__); } \
} while (0)

#define FLASH_SIZE (64 * 1024)
#define SECTOR 4096
static uint8_t flash_mem[FLASH_SIZE];
static int fault_after; /* >=0: program only this many bytes, then fail */
static int fault_skip;  /* writes to let through before fault fires */

static int mock_read(void *ctx, size_t off, uint8_t *buf, size_t len)
{
    (void)ctx;
    if (off + len > FLASH_SIZE) return -1;
    memcpy(buf, flash_mem + off, len);
    return 0;
}
static int mock_write(void *ctx, size_t off, const uint8_t *buf, size_t len)
{
    size_t i, n = len;
    (void)ctx;
    if (off + len > FLASH_SIZE) return -1;
    if (fault_skip > 0) fault_skip--;
    else if (fault_after >= 0 && (size_t)fault_after < n) {
        n = (size_t)fault_after;
        fault_after = -1;
        for (i = 0; i < n; i++) flash_mem[off + i] &= buf[i]; /* NOR */
        return -1; /* power died mid-program */
    }
    for (i = 0; i < n; i++) flash_mem[off + i] &= buf[i];
    return 0;
}
static int mock_erase(void *ctx, size_t off, size_t len)
{
    (void)ctx;
    if (off + len > FLASH_SIZE) return -1;
    memset(flash_mem + off, 0xFF, len);
    return 0;
}
static bj_flash_dev mock_dev(void)
{
    bj_flash_dev d;
    d.ctx = 0; d.read = mock_read; d.write = mock_write;
    d.erase = mock_erase; d.size = FLASH_SIZE; d.sector = SECTOR;
    return d;
}
static void fresh(babb_journal_flash *j)
{
    memset(flash_mem, 0xFF, sizeof flash_mem);
    fault_after = -1; fault_skip = 0;
    bjf_init(j, mock_dev());
    bjf_recover(j);
}
static int collect(void *ctx, const babb_mark *m)
{
    babb_mark *out = ctx;
    static unsigned n;
    if (!m) { n = 0; return 0; }
    out[n++] = *m;
    return 0;
}
static char export_buf[8192];
static unsigned export_len;
static int export_wr(void *ctx, const char *buf, unsigned len)
{
    (void)ctx;
    memcpy(export_buf + export_len, buf, len);
    export_len += len;
    export_buf[export_len] = 0;
    return 0;
}

int main(void)
{
    static babb_journal_flash j;
    static babb_core core;
    static babb_mark got[16];
    babb_app app;
    babb_totals t;
    uint32_t inst;

    /* --- append, recover, replay, export on erased flash --- */
    fresh(&j);
    CHECK(j.ready && j.marks == 0 && j.append_off == 0, "erased recover");
    babb_init(&core, 7, bjf_storage(&j));
    inst = babb_punch_begin(&core, BABB_WORK, 1000, 1005);
    CHECK(inst == 1 && j.marks == 1 && j.stubs == 1, "punch to flash");
    CHECK(babb_lap(&core, inst, BABB_LEARN, 61000, 61005) == 2, "lap");
    CHECK(j.append_off == 216, "two 108B pairs");
    /* simulated reboot */
    bjf_init(&j, mock_dev());
    CHECK(bjf_recover(&j) == 2 && j.gaps == 0 && j.torn_bytes == 0,
          "recover 2 marks");
    memset(got, 0, sizeof got); collect(0, 0);
    CHECK(bjf_replay(&j, collect, got) == 2, "replay count");
    CHECK(got[0].phase == BABB_BEGIN && got[1].phase == BABB_LAP &&
          got[1].instance2 == 2 && got[1].tick_occ == 61000,
          "replay contents");
    export_len = 0;
    CHECK(bjf_export_jsonl(&j, export_wr, 0) > 0 &&
          strstr(export_buf, "\"inst2\":2") != 0, "jsonl export");

    /* core replay: seq/instance advance, no storage writes */
    babb_init(&core, 8, bjf_storage(&j));
    CHECK(babb_replay_mark(&core, &got[0]) == 0 &&
          babb_replay_mark(&core, &got[1]) == 0, "core replay");
    CHECK(core.next_seq == 3 && core.next_instance == 3, "counters");
    CHECK(j.marks == 2, "replay wrote nothing");
    /* instance 2 left open by boot 7: interrupted -> held, and
     * fold invents no cross-boot duration */
    app_init(&app, &core); app_restore_state(&app);
    CHECK(app.running == 0 && app.suspended == 2, "interrupted held");
    babb_fold(&core, 5000, &t);
    CHECK(t.by_class_ms[BABB_WORK] == 60000 &&
          t.by_class_ms[BABB_LEARN] == 0, "no invented cross-boot time");
    /* explicit resume in new boot accrues from resume tick */
    CHECK(babb_resume(&core, 2, 5000, 5005) == 0, "resume after boot");
    babb_fold(&core, 65000, &t);
    CHECK(t.by_class_ms[BABB_LEARN] == 60000, "resumed span counts");

    /* --- torn mark: stub stands as gap, appends sector-skip --- */
    fresh(&j);
    babb_init(&core, 1, bjf_storage(&j));
    inst = babb_punch_begin(&core, BABB_WORK, 0, 0);
    fault_skip = 1; fault_after = 20; /* stub lands, die in mark */
    /* stub lands (32B), mark torn: lap must not appear */
    CHECK(babb_lap(&core, inst, BABB_WORK, 30000, 30000) == 0,
          "torn lap refused in core");
    CHECK(j.gaps == 1 && j.append_off == SECTOR, "sector poisoned");
    bjf_init(&j, mock_dev());
    CHECK(bjf_recover(&j) == 1 && j.gaps == 1 && j.max_seq == 2,
          "gap recovered, seq kept");
    CHECK(j.append_off == SECTOR && j.torn_bytes > 0, "skip at recovery");
    /* appends resume after skip; rescan finds them via chain */
    babb_init(&core, 2, bjf_storage(&j));
    core.next_seq = j.max_seq + 1;
    CHECK(babb_punch_begin(&core, BABB_TEACH, 100, 100) != 0,
          "append after skip");
    bjf_init(&j, mock_dev());
    CHECK(bjf_recover(&j) == 2 && j.gaps == 1, "resumed records found");
    memset(got, 0, sizeof got); collect(0, 0);
    bjf_replay(&j, collect, got);
    CHECK(got[1].cls == BABB_TEACH && got[1].seq == 3, "resumed contents");

    /* --- torn stub: no gap, no mark, sector skipped --- */
    fresh(&j);
    babb_init(&core, 1, bjf_storage(&j));
    fault_after = 10;
    CHECK(babb_punch_begin(&core, BABB_WORK, 0, 0) == 0, "torn stub");
    bjf_init(&j, mock_dev());
    CHECK(bjf_recover(&j) == 0 && j.gaps == 0 &&
          j.append_off == SECTOR, "torn stub recovery");

    /* --- corruption mid-journal stops recovery --- */
    fresh(&j);
    babb_init(&core, 1, bjf_storage(&j));
    inst = babb_punch_begin(&core, BABB_WORK, 0, 0);
    babb_lap(&core, inst, BABB_WORK, 1000, 1000);
    flash_mem[40] ^= 0x01; /* inside first mark payload */
    bjf_init(&j, mock_dev());
    /* first stub valid, mark corrupt: 0 marks, stub is a gap,
     * later records never trusted */
    CHECK(bjf_recover(&j) == 0 && j.gaps == 1, "corruption stops");

    /* --- garbage partition (old filesystem): torn, format fixes --- */
    memset(flash_mem, 0xA5, sizeof flash_mem);
    fault_after = -1; fault_skip = 0;
    bjf_init(&j, mock_dev());
    CHECK(bjf_recover(&j) == 0 && j.append_off == SECTOR,
          "garbage sector-skipped");
    CHECK(bjf_format(&j) == 0 && j.append_off == 0 && j.marks == 0,
          "format erases");
    babb_init(&core, 1, bjf_storage(&j));
    CHECK(babb_punch_begin(&core, BABB_WORK, 0, 0) == 1,
          "punch after format");

    /* --- capacity: refuse, never wrap --- */
    fresh(&j);
    j.append_off = FLASH_SIZE - 50; /* less than one pair */
    babb_init(&core, 1, bjf_storage(&j));
    CHECK(babb_punch_begin(&core, BABB_WORK, 0, 0) == 0,
          "full refuses");
    CHECK(bjf_capacity_marks(&j) == 0, "capacity accounting");

    /* --- absent device: writes refuse loudly --- */
    {
        bj_flash_dev none;
        memset(&none, 0, sizeof none);
        bjf_init(&j, none);
        CHECK(bjf_recover(&j) == -1 && !j.ready, "absent device");
        babb_init(&core, 1, bjf_storage(&j));
        CHECK(babb_punch_begin(&core, BABB_WORK, 0, 0) == 0 &&
              core.n_marks == 0, "no RAM-only punch");
    }

    /* --- app restore: suspended and running same-boot --- */
    fresh(&j);
    babb_init(&core, 3, bjf_storage(&j));
    inst = babb_punch_begin(&core, BABB_WORK, 0, 0);
    babb_suspend(&core, inst, 1000, 1000);
    app_init(&app, &core); app_restore_state(&app);
    CHECK(app.suspended == inst && app.running == 0, "restore suspended");
    babb_resume(&core, inst, 2000, 2000);
    app_restore_state(&app);
    CHECK(app.running == inst && app.running_cls == BABB_WORK,
          "restore running");

    printf("flash-journal: %d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
