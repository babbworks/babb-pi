/* Crash-injection + flood probes (D-32 proof obligations).
 * Power death at write boundaries, torn/corrupt bytes at every offset,
 * lane flood/overflow, occurrence latch, recovery-fold equality.
 * A documented FINDING is printed and counted separately: it is a
 * proved limitation of the current mechanism, not a hidden failure. */
#include "../core/babb.h"
#include "../port/journal.h"
#include "../port/gesture.h"
#include <stdio.h>
#include <string.h>

static int fails, checks, findings;
static long cases;
#define CHECK(c) do { checks++; if (!(c)) { fails++; \
    printf("FAIL %d %s\n", __LINE__, #c); } } while (0)
#define FINDING(c, name) do { checks++; if (c) { findings++; \
    printf("FINDING %s\n", name); } else { fails++; \
    printf("FAIL finding-not-reproduced %s\n", name); } } while (0)
#define MIN(x) ((uint64_t)(x) * 60000u)
#define PAIR 108u /* stub 32 + v3 mark 76 (D-34/D-35/anchor) */

static int totals_eq(const babb_totals *a, const babb_totals *b) {
    int i;
    for (i = 0; i < BABB_CLASS_COUNT; i++)
        if (a->by_class_ms[i] != b->by_class_ms[i]) return 0;
    return a->work_incl_related_ms == b->work_incl_related_ms &&
           a->excess_ms == b->excess_ms && a->unused_ms == b->unused_ms &&
           a->run_ms == b->run_ms && a->actor_ms == b->actor_ms &&
           a->wall_ms == b->wall_ms && a->peak == b->peak &&
           a->open_instances == b->open_instances &&
           a->suspended_instances == b->suspended_instances;
}
static int mark_eq(const babb_mark *a, const babb_mark *b) {
    return a->seq == b->seq && a->tick_occ == b->tick_occ &&
           a->tick_commit == b->tick_commit && a->boot_id == b->boot_id &&
           a->instance == b->instance && a->instance2 == b->instance2 &&
           a->cite == b->cite &&
           a->cls == b->cls && a->phase == b->phase &&
           a->stratum == b->stratum && a->sanctioned == b->sanctioned &&
           a->provided_min == b->provided_min &&
           strcmp(a->assoc, b->assoc) == 0;
}
/* Fold recovered marks with eval in the marks' own boot
 * coordinate (scenario boot 42): recovery fold must equal the
 * committed-prefix fold. Cross-boot eval invents nothing; that
 * is proved separately in test_flash_journal.c. */
static void fold_recovered(babb_mark *marks, unsigned n, uint64_t eval,
                           babb_totals *out) {
    static babb_core c; babb_storage none; unsigned i;
    memset(&none, 0, sizeof none);
    babb_init(&c, 42, none);
    for (i = 0; i < n; i++) c.marks[c.n_marks++] = marks[i];
    babb_fold(&c, eval, out);
}

/* ---- Scenario journal: assembly, citing punch, tray facet,
 *      composite lap, end, BREAK rest, end. 7 marks = 700 bytes. ---- */
static uint8_t scen_buf[8192];
static babb_mark scen_marks[16];
static unsigned scen_n;
static size_t scen_len;
static void build_scenario(void) {
    static babb_core c; babb_journal j; uint32_t a, b, r, asm_seq;
    bj_init(&j, scen_buf, sizeof scen_buf);
    babb_init(&c, 42, bj_storage(&j));
    asm_seq = babb_assembly(&c, BABB_WORK, "07G");
    a = babb_punch_citing(&c, BABB_WORK, asm_seq, MIN(0), MIN(0) + 400);
    babb_tray_facet(&c, "07", 0);
    b = babb_lap(&c, a, BABB_LEARN, MIN(30), MIN(30) + 400);
    babb_punch_end(&c, b, MIN(50), MIN(50) + 400);
    r = babb_rest(&c, 1, 15, MIN(50), MIN(50) + 400);
    babb_punch_end(&c, r, MIN(80), MIN(80) + 400);
    scen_n = (unsigned)c.n_marks; scen_len = j.len;
    memcpy(scen_marks, c.marks, scen_n * sizeof(babb_mark));
}

/* Truncation at every byte offset = power death at every write
 * boundary and inside every record field. */
static void probe_truncation(void) {
    size_t cut;
    for (cut = 0; cut <= scen_len; cut++) {
        static uint8_t buf[8192]; babb_journal j;
        babb_mark out[16]; unsigned n, want_marks, want_gaps, i;
        babb_totals got, want; static babb_core pc; babb_storage none;
        cases++;
        memcpy(buf, scen_buf, scen_len);
        bj_init(&j, buf, sizeof buf);
        bj_recover(&j, cut);
        n = bj_replay(&j, out, 16);
        want_marks = (unsigned)(cut / PAIR);
        want_gaps = (cut % PAIR >= 32) ? 1 : 0;
        CHECK(n == want_marks && j.marks == want_marks);
        CHECK(j.gaps == want_gaps);
        CHECK(j.stubs == want_marks + want_gaps);
        CHECK(j.len == want_marks * PAIR + want_gaps * 32u);
        CHECK(j.torn_bytes == cut - j.len);
        for (i = 0; i < n; i++) CHECK(mark_eq(&out[i], &scen_marks[i]));
        /* Recovery fold == fold of exactly the committed prefix. */
        memset(&none, 0, sizeof none); babb_init(&pc, 42, none);
        for (i = 0; i < want_marks; i++) pc.marks[pc.n_marks++] = scen_marks[i];
        babb_fold(&pc, MIN(90), &want);
        fold_recovered(out, n, MIN(90), &got);
        CHECK(totals_eq(&got, &want));
        /* Occurrence ticks survive recovery byte-exact. */
        for (i = 0; i < n; i++)
            CHECK(out[i].tick_occ == scen_marks[i].tick_occ &&
                  out[i].tick_commit == scen_marks[i].tick_commit);
    }
    printf("truncation: %zu offsets\n", scen_len + 1);
}

/* Single-byte corruption at every offset: recovery stops at the
 * corrupted record, prefix intact, nothing later trusted. */
static void probe_corruption(void) {
    size_t off;
    for (off = 0; off < scen_len; off++) {
        static uint8_t buf[8192]; babb_journal j;
        babb_mark out[16]; unsigned n, want_marks, want_gaps, i;
        cases++;
        memcpy(buf, scen_buf, scen_len);
        buf[off] ^= 0xFF;
        bj_init(&j, buf, sizeof buf);
        bj_recover(&j, scen_len);
        n = bj_replay(&j, out, 16);
        want_marks = (unsigned)(off / PAIR);
        want_gaps = (off % PAIR >= 32) ? 1 : 0;
        CHECK(n == want_marks);
        CHECK(j.gaps == want_gaps);
        CHECK(j.torn_bytes == scen_len - j.len && j.torn_bytes > 0);
        for (i = 0; i < n; i++) CHECK(mark_eq(&out[i], &scen_marks[i]));
    }
    printf("corruption: %zu offsets\n", scen_len);
}

/* Garbage/torn tails of every length class, then append resumes. */
static void probe_garbage_tail(void) {
    static const size_t lens[] = {1, 15, 16, 31, 32, 63, 64, 95, 96, 128, 200};
    static const uint8_t pats[] = {0x00, 0xFF, 0xA5, 0x42};
    size_t li, pi, i;
    for (li = 0; li < sizeof lens / sizeof lens[0]; li++)
        for (pi = 0; pi < sizeof pats; pi++) {
            static uint8_t buf[8192]; babb_journal j; babb_mark out[16];
            unsigned n;
            cases++;
            memcpy(buf, scen_buf, scen_len);
            for (i = 0; i < lens[li]; i++) buf[scen_len + i] = pats[pi];
            bj_init(&j, buf, sizeof buf);
            bj_recover(&j, scen_len + lens[li]);
            n = bj_replay(&j, out, 16);
            CHECK(n == scen_n && j.gaps == 0);
            CHECK(j.len == scen_len && j.torn_bytes == lens[li]);
            /* Appends resume from last good with correct chain. */
            CHECK(bj_write_stub(&j, 900, MIN(90), 42) == 0);
            { babb_mark m; memset(&m, 0, sizeof m); m.seq = 900;
              m.tick_occ = MIN(90); m.phase = BABB_BEGIN; m.instance = 9;
              CHECK(bj_write_mark(&j, &m) == 0); }
            bj_recover(&j, j.len);
            CHECK(j.marks == scen_n + 1 && j.gaps == 0);
        }
    printf("garbage tails: %zu cases\n",
           (sizeof lens / sizeof lens[0]) * sizeof pats);
}

/* ---- Power-death wrapper around the real journal ---- */
typedef struct {
    babb_journal *j;
    int fail_call;   /* 1-based storage call to fail, 0 = never */
    int calls;
} crash_t;
static int crash_stub(void *ctx, uint32_t seq, uint64_t tick, uint32_t boot) {
    crash_t *x = ctx;
    if (++x->calls == x->fail_call) return -1; /* died before stub landed */
    return bj_write_stub(x->j, seq, tick, boot);
}
static int crash_mark(void *ctx, const babb_mark *m) {
    crash_t *x = ctx;
    if (++x->calls == x->fail_call) return -1; /* stub stands: typed gap */
    return bj_write_mark(x->j, m);
}

static babb_core *fresh_crash(crash_t *x, babb_journal *j, uint8_t *buf,
                              size_t cap) {
    static babb_core c; babb_storage s;
    bj_init(j, buf, cap);
    x->j = j; x->fail_call = 0; x->calls = 0;
    s.ctx = x; s.write_stub = crash_stub; s.write_mark = crash_mark;
    babb_init(&c, 42, s);
    return &c;
}
/* Reboot: recover journal bytes, replay. Returns mark count. */
static unsigned reboot(babb_journal *j, babb_mark *out) {
    size_t len = j->len;
    bj_recover(j, len);
    return bj_replay(j, out, 16);
}

/* Death at each boundary of assembly -> citing punch -> tray facet. */
static void probe_death_assembly_facet(void) {
    int fail;
    for (fail = 1; fail <= 6; fail++) {
        static uint8_t buf[8192]; babb_journal j; crash_t x;
        babb_core *c = fresh_crash(&x, &j, buf, sizeof buf);
        babb_mark out[16]; unsigned n; uint32_t asm_seq, inst = 0;
        babb_totals t; cases++;
        x.fail_call = fail;
        asm_seq = babb_assembly(c, BABB_WORK, "07G");       /* calls 1,2 */
        if (asm_seq)
            inst = babb_punch_citing(c, BABB_WORK, asm_seq,
                                     MIN(0), MIN(0) + 400); /* calls 3,4 */
        if (inst) babb_tray_facet(c, "07", 0);              /* calls 5,6 */
        n = reboot(&j, out);
        /* Committed marks are exactly the successful pairs before fail. */
        CHECK(n == (unsigned)((fail - 1) / 2));
        CHECK(j.gaps == (unsigned)(fail % 2 == 0));
        fold_recovered(out, n, MIN(60), &t);
        if (n < 2) CHECK(t.run_ms == 0); /* assembly alone / no punch */
        /* Next seq never reuses a gap's identity. */
        x.fail_call = 0;
        { uint32_t before = c->next_seq;
          CHECK(babb_punch_begin(c, BABB_WORK, MIN(70), MIN(70)) != 0);
          CHECK(c->marks[c->n_marks - 1].seq == before); }
    }
    printf("death assembly/cite/facet: 6 boundaries\n");
}

/* Death at each boundary of a composite lap (D-35): one stub+mark
 * write, so pair-or-neither at every boundary. Death before stub:
 * neither, old instance still open. Death after stub: typed gap,
 * neither, old instance still open. Never end-alone. */
static void probe_death_lap(void) {
    int fail;
    for (fail = 3; fail <= 4; fail++) {
        static uint8_t buf[8192]; babb_journal j; crash_t x;
        babb_core *c = fresh_crash(&x, &j, buf, sizeof buf);
        babb_mark out[16]; unsigned n; uint32_t a, b; babb_totals t;
        cases++;
        a = babb_punch_begin(c, BABB_WORK, MIN(0), MIN(0)); /* calls 1,2 */
        x.fail_call = fail;
        b = babb_lap(c, a, BABB_LEARN, MIN(30), MIN(30));   /* calls 3,4 */
        n = reboot(&j, out);
        fold_recovered(out, n, MIN(60), &t);
        CHECK(b == 0 && n == 1);               /* neither half commits */
        CHECK(t.open_instances == 1);          /* old instance lives */
        CHECK(t.by_class_ms[BABB_WORK] == MIN(60));
        CHECK(t.by_class_ms[BABB_LEARN] == 0); /* no successor born */
        CHECK(j.gaps == (unsigned)(fail == 4)); /* stub = typed gap */
    }
    /* And whole: composite commits as ONE mark, fold splits cleanly,
     * switch class included. */
    { static uint8_t buf[8192]; babb_journal j; crash_t x;
      babb_core *c = fresh_crash(&x, &j, buf, sizeof buf);
      babb_mark out[16]; unsigned n; uint32_t a, b; babb_totals t;
      cases++;
      a = babb_punch_begin(c, BABB_WORK, MIN(0), MIN(0));
      b = babb_lap(c, a, BABB_TEACH, MIN(30), MIN(30));
      CHECK(b != 0 && c->n_marks == 2);
      CHECK(c->marks[1].phase == BABB_LAP &&
            c->marks[1].instance == a && c->marks[1].instance2 == b &&
            c->marks[1].cls == BABB_TEACH);
      n = reboot(&j, out);
      CHECK(n == 2 && out[1].phase == BABB_LAP && out[1].instance2 == b);
      fold_recovered(out, n, MIN(50), &t);
      CHECK(t.by_class_ms[BABB_WORK] == MIN(30) &&
            t.by_class_ms[BABB_TEACH] == MIN(20) &&
            t.open_instances == 1); }
    printf("death composite lap: pair-or-neither at every boundary\n");
}

/* ---- Flood / overflow / lane order ---- */
static babb_mark intention(uint8_t phase, uint32_t inst, uint64_t occ) {
    babb_mark m; memset(&m, 0, sizeof m);
    m.phase = phase; m.instance = inst; m.tick_occ = occ;
    m.stratum = BABB_REPORTED; return m;
}
static const int lane_bound_expect[LANE_COUNT] = {8, 8, 4, 16, 16, 4};

static void probe_flood_bounds(void) {
    int lane, i;
    for (lane = 0; lane < LANE_COUNT; lane++) {
        static babb_core c; babb_storage none; int accepted = 0, refused = 0;
        cases++;
        memset(&none, 0, sizeof none); babb_init(&c, 1, none);
        for (i = 0; i < lane_bound_expect[lane] + 10; i++) {
            babb_mark m = intention(BABB_FACET, (uint32_t)i, (uint64_t)i);
            /* Space model submits 10 s: isolate lane bound from the
             * 6/min rate limit proved separately below. */
            if (babb_submit_at(&c, (babb_lane)lane, &m,
                               (uint64_t)i * 10000u) == 0) accepted++;
            else refused++;
        }
        CHECK(accepted == lane_bound_expect[lane]);
        CHECK(refused == 10 && c.refusals == 10); /* loud, counted */
        CHECK(c.n_marks == 0);                     /* log unchanged */
        CHECK(babb_pump(&c, 1000) == (size_t)accepted);
        for (i = 0; i < accepted; i++)             /* FIFO in lane */
            CHECK(c.marks[i].instance == (uint32_t)i);
    }
    printf("flood bounds: %d lanes\n", LANE_COUNT);
}

static void probe_flood_priority(void) {
    static babb_core c; babb_storage none; int lane, i;
    /* Saturate every lower lane, then boundary: boundary writes first,
     * zero lower-lane writes ahead of it. */
    cases++;
    memset(&none, 0, sizeof none); babb_init(&c, 1, none);
    for (lane = LANE_COUNT - 1; lane >= LANE_DISPOSITION; lane--)
        for (i = 0; i < lane_bound_expect[lane]; i++) {
            babb_mark m = intention(BABB_FACET, (uint32_t)(lane * 100 + i), 0);
            CHECK(babb_submit_at(&c, (babb_lane)lane, &m,
                                 (uint64_t)(LANE_COUNT - lane) * 200000u +
                                 (uint64_t)i * 10000u) == 0);
        }
    { babb_mark b = intention(BABB_BEGIN, 777, 12345);
      b.stratum = BABB_ENACTED;
      CHECK(babb_submit(&c, LANE_BOUNDARY, &b) == 0); }
    CHECK(babb_pump(&c, 20000) == 8 + 4 + 16 + 16 + 4 + 1);
    CHECK(c.marks[0].instance == 777 && c.marks[0].tick_occ == 12345);
    /* Lane order thereafter: disposition, anchor, assembly, model, sync. */
    CHECK(c.marks[1].instance / 100 == LANE_DISPOSITION);
    CHECK(c.marks[9].instance / 100 == LANE_ANCHOR);
    CHECK(c.marks[13].instance / 100 == LANE_ASSEMBLY);
    CHECK(c.marks[29].instance / 100 == LANE_MODEL);
    CHECK(c.marks[45].instance / 100 == LANE_SYNC);
    printf("flood priority: saturated lower lanes, boundary first\n");
}

/* Boundary submitted during a model-lane write (interrupt) pre-empts
 * the remaining model queue: latency = one intention. */
typedef struct { babb_core *c; int injected; } inject_t;
static int inject_stub(void *ctx, uint32_t seq, uint64_t tick, uint32_t boot) {
    (void)ctx; (void)seq; (void)tick; (void)boot; return 0;
}
static int inject_mark(void *ctx, const babb_mark *m) {
    inject_t *x = ctx; (void)m;
    if (!x->injected) {
        babb_mark b = intention(BABB_BEGIN, 777, 5000);
        b.stratum = BABB_ENACTED; x->injected = 1;
        babb_submit(x->c, LANE_BOUNDARY, &b);
    }
    return 0;
}
static void probe_flood_preempt(void) {
    static babb_core c; inject_t x; babb_storage s; int i;
    cases++;
    x.c = &c; x.injected = 0;
    s.ctx = &x; s.write_stub = inject_stub; s.write_mark = inject_mark;
    babb_init(&c, 1, s);
    for (i = 0; i < 16; i++) {
        babb_mark m = intention(BABB_FACET, (uint32_t)i, 0);
        CHECK(babb_submit_at(&c, LANE_MODEL, &m,
                             (uint64_t)i * 10000u) == 0);
    }
    CHECK(babb_pump(&c, 6000) == 17);
    CHECK(c.marks[0].instance == 0);       /* in-flight model intention */
    CHECK(c.marks[1].instance == 777);     /* boundary next: 1-intention latency */
    CHECK(c.marks[2].instance == 1);       /* model resumes FIFO */
    printf("flood preempt: boundary latency one intention\n");
}

/* Journal-full and core-capacity refusal: log unchanged, loud. */
static void probe_capacity_refusal(void) {
    static uint8_t buf[PAIR * 2]; babb_journal j; static babb_core c;
    babb_storage none; size_t len_before;
    cases++;
    bj_init(&j, buf, sizeof buf);
    babb_init(&c, 1, bj_storage(&j));
    CHECK(babb_punch_begin(&c, BABB_WORK, 0, 0) != 0);
    CHECK(babb_punch_begin(&c, BABB_LEARN, MIN(1), MIN(1)) != 0);
    len_before = j.len;
    CHECK(babb_punch_begin(&c, BABB_TEACH, MIN(2), MIN(2)) == 0);
    CHECK(j.len == len_before && c.n_marks == 2); /* nothing half-written */
    CHECK(bj_capacity_marks(&j) == 0 && bj_free(&j) == 0);
    /* Stub fits but mark does not: typed gap, seq not reused. */
    { static uint8_t buf2[PAIR + 32]; babb_journal j2; static babb_core c2;
      babb_mark out[16]; unsigned n;
      bj_init(&j2, buf2, sizeof buf2);
      babb_init(&c2, 1, bj_storage(&j2));
      CHECK(babb_punch_begin(&c2, BABB_WORK, 0, 0) != 0);
      CHECK(babb_punch_begin(&c2, BABB_LEARN, MIN(1), MIN(1)) == 0);
      n = reboot(&j2, out);
      CHECK(n == 1 && j2.gaps == 1);
      CHECK(c2.next_seq == 3); }
    /* Core mark capacity incl. queued intentions: no array overrun. */
    memset(&none, 0, sizeof none); babb_init(&c, 1, none);
    c.n_marks = BABB_MAX_MARKS - 2;
    { babb_mark m = intention(BABB_FACET, 1, 0);
      CHECK(babb_submit(&c, LANE_MODEL, &m) == 0);
      CHECK(babb_submit(&c, LANE_MODEL, &m) == 0);
      CHECK(babb_submit(&c, LANE_MODEL, &m) == -1);
      CHECK(babb_pump(&c, 0) == 2 && c.n_marks == BABB_MAX_MARKS); }
    printf("capacity refusal: journal-full, stub-only space, core cap\n");
}

/* Occurrence latch preservation under bounce/double/hold/both and
 * through journal recovery (occurrence never becomes commit). */
static void probe_occurrence(void) {
    gesture_classifier g; gesture o;
    cases++;
    gesture_init(&g);
    gesture_edge(&g, 0, 1, 1000); gesture_edge(&g, 0, 0, 1005);
    gesture_edge(&g, 0, 1, 1010); gesture_edge(&g, 0, 0, 1200);
    gesture_edge(&g, 0, 1, 1400); gesture_edge(&g, 0, 0, 1500);
    CHECK(gesture_poll(&g, 2000, &o) && o.kind == G_L2 &&
          o.tick_occ == 1000 && o.tick_commit == 2000);
    gesture_init(&g);
    gesture_edge(&g, 1, 1, 5000);
    CHECK(gesture_poll(&g, 5600, &o) && o.kind == G_RHOLD &&
          o.tick_occ == 5000 && o.tick_commit == 5600);
    gesture_init(&g);
    gesture_edge(&g, 0, 1, 9000); gesture_edge(&g, 1, 1, 9040);
    gesture_edge(&g, 0, 0, 9200); gesture_edge(&g, 1, 0, 9210);
    CHECK(gesture_poll(&g, 9300, &o) && o.kind == G_BOTH1 &&
          o.tick_occ == 9000);
    /* Model rate limit 6/min (designer default): rolling window on
     * coordinator clock, loud refusal, boundary unaffected, mute=0. */
    { static babb_core c; babb_storage none; int i, accepted = 0;
      memset(&none, 0, sizeof none); babb_init(&c, 1, none);
      for (i = 0; i < 16; i++) {
          babb_mark m = intention(BABB_FACET, (uint32_t)i, 0);
          if (babb_submit_at(&c, LANE_MODEL, &m, 1000) == 0) accepted++;
      }
      CHECK(accepted == 6 && c.rate_refusals == 10);
      /* Boundary punch still accepted during model rate refusal. */
      { babb_mark b = intention(BABB_BEGIN, 777, 1000);
        b.stratum = BABB_ENACTED;
        CHECK(babb_submit_at(&c, LANE_BOUNDARY, &b, 1000) == 0); }
      /* Window rolls: 60 s after first stamps, model accepted again. */
      { babb_mark m = intention(BABB_FACET, 99, 0);
        CHECK(babb_submit_at(&c, LANE_MODEL, &m, 61000) == 0); }
      /* Rate 0 = model mute, still loud. */
      c.model_rate_per_min = 0;
      { babb_mark m = intention(BABB_FACET, 100, 0);
        CHECK(babb_submit_at(&c, LANE_MODEL, &m, 999999) == -1); } }
    printf("occurrence latch: bounce/double/hold/both preserved\n");
}

int main(void) {
    build_scenario();
    CHECK(scen_n == 7 && scen_len == 7 * PAIR);
    probe_truncation();
    probe_corruption();
    probe_garbage_tail();
    probe_death_assembly_facet();
    probe_death_lap();
    probe_flood_bounds();
    probe_flood_priority();
    probe_flood_preempt();
    probe_capacity_refusal();
    probe_occurrence();
    printf("crash-flood: %ld cases, %d checks, %d failures, %d findings\n",
           cases, checks, fails, findings);
    return fails ? 1 : 0;
}
