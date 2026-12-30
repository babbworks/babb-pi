/* A log as large as the flash can hold: it must stay whole, keep its newest
 * records and fold quickly. Build with -DBABB_MAX_MARKS=14500. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "logbook.h"
#include "records.h"

static logbook l;
static int stub(void *c, uint32_t s, uint64_t t, uint32_t b) { (void)c; (void)s; (void)t; (void)b; return 0; }
static int mark(void *c, const babb_mark *m) { (void)c; (void)m; return 0; }

static uint32_t seq = 1;
static void add(int phase, int stratum, uint32_t boot, uint64_t tick, uint32_t inst,
                uint32_t cite, const char *assoc, int min, uint32_t wall) {
    babb_mark m;
    memset(&m, 0, sizeof m);
    m.seq = seq++; m.phase = (uint8_t)phase; m.stratum = (uint8_t)stratum; m.boot_id = boot;
    m.tick_occ = m.tick_commit = tick; m.instance = inst; m.cite = cite;
    m.provided_min = (uint16_t)min; m.wall_epoch_min = wall;
    if (assoc) strncpy(m.assoc, assoc, sizeof m.assoc - 1);
    assert(!babb_replay_mark(&l.core, &m));
}

int main(void) {
    babb_storage s = { NULL, stub, mark };
    lb_init(&l, 100000, s);
    /* one power-up an hour; each holds an anchor and four ten-minute stretches;
     * every tenth power-up corrects a start by five minutes */
    uint32_t inst = 1, boot, base = 29000000;
    for (boot = 1; l.core.n_marks + 16 < BABB_MAX_MARKS; boot++) {
        uint32_t wall = base + boot * 60;
        add(BABB_ANCHOR, BABB_ENACTED, boot, 0, 0, 0, NULL, 0, wall);
        uint32_t first = inst;
        for (int k = 0; k < 4; k++, inst++) {
            add(BABB_BEGIN, BABB_ENACTED, boot, (10 + k * 12) * 60000ull, inst, 0, NULL, 0, 0);
            add(BABB_END, BABB_ENACTED, boot, (20 + k * 12) * 60000ull, inst, 0, NULL, 0, 0);
        }
        if (boot % 10 == 0) {
            uint32_t said = seq;
            add(BABB_FACET, BABB_REPORTED, boot, 59 * 60000ull, first, 0, "S-", 5, 0);
            add(BABB_FACET, BABB_ENACTED, boot, 59 * 60000ull, first, said, NULL, 0, 0);
        }
    }
    uint32_t last = inst - 1;
    add(BABB_ANCHOR, BABB_ENACTED, 100000, 0, 0, 0, NULL, 0, base + boot * 60);

    clock_t t0 = clock();
    lb_fold(&l);
    static lb_record r[LB_MAX_RECORDS];
    int n = lb_records(&l, r, LB_MAX_RECORDS, 1000);
    double ms = (clock() - t0) * 1000.0 / CLOCKS_PER_SEC;

    assert(n == LB_MAX_RECORDS);
    assert(r[n - 1].key == last);                   /* the newest is listed */
    assert(r[0].key == last - LB_MAX_RECORDS + 1);  /* the oldest drop off */
    assert(r[n - 1].worked_ms == 10 * 60000);

    /* totals count every stretch in the window, listed or not: 14 days back
     * holds far more than the list */
    lb_totals t;
    int64_t now = 14 * 24 * 60 * 60000ll;
    lb_span(&l, &t, -now, 1000, 1000);
    int stretches = (int)(t.ms[K_WORK] / (10 * 60000));
    assert(stretches > LB_MAX_RECORDS);

    printf("scale: %zu entries, fold and list %.1f ms, all checks passed\n", l.core.n_marks, ms);
    return 0;
}
