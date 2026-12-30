#include "../core/babb.h"
#include <stdio.h>
#include <string.h>
static int fails = 0, checks = 0;
#define CHECK(cond, name) do { checks++; if (!(cond)) { fails++; \
    printf("FAIL %s (line %d)\n", name, __LINE__); } } while (0)
#define MIN(x) ((uint64_t)(x) * 60000u)

/* Stub-first recording storage; can simulate crash after stub. */
typedef struct { int stubs, marks, crash_after_stub; uint32_t last_stub_seq; } rec_t;
static int w_stub(void *ctx, uint32_t seq, uint64_t tick, uint32_t boot) {
    rec_t *r = ctx; (void)tick; (void)boot;
    r->stubs++; r->last_stub_seq = seq; return 0;
}
static int w_mark(void *ctx, const babb_mark *m) {
    rec_t *r = ctx; (void)m;
    if (r->crash_after_stub) return -1; /* power died: stub stands, gap */
    r->marks++; return 0;
}
static babb_core fresh(rec_t *r) {
    babb_core c; babb_storage s; memset(r, 0, sizeof *r);
    s.ctx = r; s.write_stub = w_stub; s.write_mark = w_mark;
    babb_init(&c, 7, s); return c;
}

int main(void) {
    rec_t r; babb_core c; babb_totals t; uint32_t a, b;

    /* Basic punch + fold, occurrence not commit (FND-006). */
    c = fresh(&r);
    a = babb_punch_begin(&c, BABB_WORK, MIN(0), MIN(0) + 400);
    babb_punch_end(&c, a, MIN(60), MIN(60) + 400);
    babb_fold(&c, MIN(60), &t);
    CHECK(t.by_class_ms[BABB_WORK] == MIN(60), "work 60m occurrence-based");
    CHECK(r.stubs == 2 && r.marks == 2, "stub before every mark");

    /* Crash after stub: mark absent, stub recorded = typed gap (D-32). */
    c = fresh(&r); r.crash_after_stub = 1;
    babb_punch_begin(&c, BABB_WORK, MIN(0), MIN(0));
    CHECK(r.stubs == 1 && c.n_marks == 0, "crash leaves stub gap, no lie");

    /* Lap atomic pair, same tick, no gap/overlap (D-23). */
    c = fresh(&r);
    a = babb_punch_begin(&c, BABB_WORK, MIN(0), MIN(0));
    b = babb_lap(&c, a, BABB_LEARN, MIN(30), MIN(30));
    babb_punch_end(&c, b, MIN(50), MIN(50));
    babb_fold(&c, MIN(50), &t);
    CHECK(t.by_class_ms[BABB_WORK] == MIN(30) &&
          t.by_class_ms[BABB_LEARN] == MIN(20), "lap splits cleanly");

    /* Suspension: instance lives through pause (D-25). */
    c = fresh(&r);
    a = babb_punch_begin(&c, BABB_WORK, MIN(0), MIN(0));
    babb_suspend(&c, a, MIN(10), MIN(10));
    b = babb_punch_begin(&c, BABB_TEACH, MIN(20), MIN(20)); /* new while susp */
    babb_punch_end(&c, b, MIN(30), MIN(30));
    babb_resume(&c, a, MIN(40), MIN(40));
    babb_punch_end(&c, a, MIN(50), MIN(50));
    babb_fold(&c, MIN(50), &t);
    CHECK(t.by_class_ms[BABB_WORK] == MIN(20), "suspended time excluded");
    CHECK(t.by_class_ms[BABB_TEACH] == MIN(10), "concurrent instance");
    CHECK(t.peak == 2, "peak concurrency 2");

    /* Disposition: ended at pause start, reported (D-26). */
    c = fresh(&r);
    a = babb_punch_begin(&c, BABB_WORK, MIN(0), MIN(0));
    babb_suspend(&c, a, MIN(10), MIN(10));
    babb_disposition(&c, a, MIN(10), MIN(600));
    babb_fold(&c, MIN(600), &t);
    CHECK(t.by_class_ms[BABB_WORK] == MIN(10) && t.suspended_instances == 0,
          "disposition ends at pause start");

    /* BREAK excess/unused shown (D-21/D-27). */
    c = fresh(&r);
    a = babb_rest(&c, 1, 15, MIN(0), MIN(0));
    babb_punch_end(&c, a, MIN(30), MIN(30));
    b = babb_rest(&c, 0, 20, MIN(30), MIN(30));
    babb_punch_end(&c, b, MIN(40), MIN(40));
    babb_fold(&c, MIN(40), &t);
    CHECK(t.excess_ms == MIN(15) && t.unused_ms == MIN(10), "excess/unused");
    CHECK(c.marks[0].sanctioned == 1 && c.marks[2].sanctioned == 0,
          "break sanction vs regular rest");

    /* RELATED counts toward work by declared method (D-22). */
    c = fresh(&r);
    a = babb_punch_begin(&c, BABB_WORK, MIN(0), MIN(0));
    b = babb_punch_begin(&c, BABB_RELATED, MIN(10), MIN(10));
    babb_punch_end(&c, b, MIN(40), MIN(40));
    babb_punch_end(&c, a, MIN(60), MIN(60));
    babb_fold(&c, MIN(60), &t);
    CHECK(t.work_incl_related_ms == MIN(90), "work incl related 90");
    CHECK(t.run_ms == MIN(90) && t.wall_ms == MIN(60), "run vs wall");

    /* Assembly projected, punch cites it, plan alone counts nothing. */
    c = fresh(&r);
    { uint32_t asm_seq = babb_assembly(&c, BABB_WORK, "07G");
      babb_fold(&c, MIN(60), &t);
      CHECK(t.run_ms == 0, "assembly alone is not time");
      a = babb_punch_citing(&c, BABB_WORK, asm_seq, MIN(0), MIN(0));
      CHECK(c.marks[c.n_marks - 1].cite == asm_seq, "punch cites assembly");
      babb_punch_end(&c, a, MIN(25), MIN(25));
      babb_fold(&c, MIN(25), &t);
      CHECK(t.by_class_ms[BABB_WORK] == MIN(25), "cited punch counts"); }

    /* Tray: facet while open ok, after close refused (D-29). */
    c = fresh(&r);
    a = babb_punch_begin(&c, BABB_WORK, MIN(0), MIN(0));
    CHECK(babb_tray_facet(&c, "07", 0) == 0, "tray facet in-moment");
    babb_tray_close(&c); /* screen sleep */
    CHECK(babb_tray_facet(&c, "08", 0) == -1, "tray closed = reflect path");

    /* Lane priority: boundary queued after model writes first (D-32). */
    c = fresh(&r);
    { babb_mark model; memset(&model, 0, sizeof model);
      model.phase = BABB_FACET; model.stratum = BABB_REPORTED;
      babb_submit(&c, LANE_MODEL, &model);
      a = babb_punch_begin(&c, BABB_WORK, MIN(0), MIN(0)); /* pumps all */
      CHECK(c.marks[0].phase == BABB_BEGIN && c.marks[1].phase == BABB_FACET,
            "boundary lane ahead of model lane"); }

    /* Overflow refuses loudly (D-32). */
    c = fresh(&r);
    { babb_mark m; int i, refused = 0; memset(&m, 0, sizeof m);
      m.phase = BABB_FACET;
      for (i = 0; i < BABB_QUEUE_PER_LANE + 3; i++)
          if (babb_submit_at(&c, LANE_MODEL, &m, (uint64_t)i * 10000u))
              refused++; /* spaced: lane bound, not rate limit */
      CHECK(refused == 3 && c.refusals == 3, "overflow loud refusal"); }

    /* Today framing (D-28). */
    CHECK(babb_is_today(&c, 600, 0) && !babb_is_today(&c, 600, -1),
          "today framing");

    printf("%d checks, %d failures\n", checks, fails);
    return fails ? 1 : 0;
}
