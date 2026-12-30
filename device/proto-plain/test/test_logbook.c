#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "logbook.h"
#include "name.h"
#include "journal.h"

#define MIN 60000ull
static uint8_t flash[64 * 1024];
static int broken;
static babb_storage real;
static int stub(void *c, uint32_t s, uint64_t t, uint32_t b) {
    return broken ? -1 : real.write_stub(c, s, t, b);
}

/* Power-cycle: recover the journal bytes and replay them into a fresh core. */
static void boot(logbook *l, babb_journal *j, uint32_t boot_id, size_t len) {
    static babb_mark marks[BABB_MAX_MARKS];
    bj_init(j, flash, sizeof flash);
    bj_recover(j, len);
    unsigned n = bj_replay(j, marks, BABB_MAX_MARKS);
    real = bj_storage(j);
    babb_storage s = real;
    s.write_stub = stub;
    lb_init(l, boot_id, s);
    for (unsigned i = 0; i < n; i++) assert(!babb_replay_mark(&l->core, &marks[i]));
    lb_fold(l);
}

int main(void) {
    static logbook l;
    babb_journal j;
    boot(&l, &j, 1, 0);
    assert(lb_stage_of(&l) == LB_EMPTY);
    assert(lb_genesis(&l, "", 10) && lb_open_next(&l, 10) == -1 && lb_anchor(&l, 100, 0, 10, 0));

    name_entry n = {0};
    name_press(&n, EV_BOTH); assert(!n.done);           /* no empty name */
    name_press(&n, EV_HOLD_B); name_press(&n, EV_B);    /* H, I */
    name_press(&n, EV_A); name_press(&n, EV_B); name_press(&n, EV_A);
    assert(!strcmp(n.text, "IJ"));
    name_press(&n, EV_HOLD_A); assert(!strcmp(n.text, "I"));
    for (int i = 0; i < 20; i++) name_press(&n, EV_A);
    assert(n.len == NAME_MAX_LEN && n.at == NAME_DONE);
    name_press(&n, EV_A); assert(n.done);

    assert(!lb_genesis(&l, "MORGEN", 20));
    assert(lb_genesis(&l, "OTHER", 21));                 /* once only */
    assert(lb_stage_of(&l) == LB_OPENING_NOW && lb_next_group(&l) == G_IN);
    assert(lb_open_next(&l, 22) == G_IN && lb_open_next(&l, 23) == G_IN);
    assert(lb_next_group(&l) == G_IS);
    size_t half = j.len;                       /* power lost part way */
    boot(&l, &j, 1, half);
    assert(lb_stage_of(&l) == LB_OPENING_NOW && lb_next_group(&l) == G_IS);
    int last = G_IS, g;
    while ((g = lb_open_next(&l, 24)) > 0) { assert(g >= last); last = g; }
    assert(g == 0 && last == G_TO && lb_stage_of(&l) == LB_READY);
    assert(l.core.n_marks == (size_t)LB_OPENING_N + 1);
    assert(!strcmp(lb_owner(&l), "MORGEN"));
    assert(lb_clock(&l, 25) == -1);
    assert(!lb_anchor(&l, 600, -300, 1000, 0));             /* 10:00 UTC, UTC-5 */
    assert(lb_clock(&l, 1000) == 5 * 60);

    assert(lb_press(&l, EV_B, 2000) == 0 && l.p.kind == K_TEACH);
    assert(lb_press(&l, EV_A, 10 * MIN) == 1 && l.p.state == ST_IN && l.p.kind == K_TEACH);
    assert(lb_press(&l, EV_A, 20 * MIN) == 1 && l.p.state == ST_PAUSED);
    assert(lb_press(&l, EV_A, 25 * MIN) == 1 && l.p.state == ST_IN);
    broken = 1;                                          /* flash fails */
    size_t before = l.core.n_marks;
    assert(lb_press(&l, EV_B, 26 * MIN) == -1);
    assert(l.p.state == ST_IN && l.core.n_marks == before);
    broken = 0;
    before = l.core.n_marks;
    assert(lb_tell(&l, END_START, 5, 30 * MIN) == 1);
    assert(l.p.start_told && l.p.start_ms == (int64_t)(5 * MIN));
    const babb_mark *said = &l.core.marks[before], *ok = &l.core.marks[before + 1];
    assert(l.core.n_marks == before + 2 && said->stratum == BABB_REPORTED && !said->cite);
    assert(ok->stratum == BABB_ENACTED && ok->cite == said->seq && ok->instance == said->instance);

    size_t len = j.len;
    boot(&l, &j, 2, len);                                /* open across power-off */
    assert(l.p.state == ST_IN && l.p.kind == K_TEACH && l.p.start_told);
    assert(lb_stage_of(&l) == LB_READY && !strcmp(lb_owner(&l), "MORGEN"));
    assert(lb_clock(&l, l.p.start_ms) == -1);            /* no anchor this boot yet */
    assert(!lb_anchor(&l, 660, -300, 1000, 0));             /* an hour later */
    assert(lb_clock(&l, l.p.start_ms) >= 0);
    assert(lb_tell(&l, END_END, 10, 20 * MIN) == 1);
    assert(l.p.state == ST_OUT && l.p.end_told && l.p.end_ms == (int64_t)(10 * MIN));

    len = j.len;
    boot(&l, &j, 3, len);
    assert(l.p.state == ST_OUT && l.p.ended);

    /* a statement with no confirmation (power lost between the two) moves nothing */
    babb_mark lone;
    memset(&lone, 0, sizeof lone);
    lone.phase = BABB_FACET; lone.stratum = BABB_REPORTED; lone.provided_min = 30;
    lone.instance = 99; lone.tick_occ = 40 * MIN;
    int64_t end_before = l.p.end_ms;
    assert(!babb_submit(&l.core, LANE_DISPOSITION, &lone) && babb_pump(&l.core, 40 * MIN) == 1);
    lb_fold(&l);
    assert(l.p.state == ST_OUT && l.p.end_ms == end_before);

    /* told times written the older way are still read */
    assert(babb_punch_begin(&l.core, BABB_WORK, 50 * MIN, 0));
    lb_fold(&l);
    lone.phase = BABB_DISPOSITION; lone.instance = l.instance;
    lone.provided_min = 5; lone.tick_occ = 70 * MIN;
    assert(!babb_submit(&l.core, LANE_DISPOSITION, &lone) && babb_pump(&l.core, 70 * MIN) == 1);
    lb_fold(&l);
    assert(l.p.state == ST_OUT && l.p.end_told && l.p.end_ms == (int64_t)(65 * MIN));

    /* print one told begin and end for tool/materialize.py */
    if (getenv("DUMP")) {
        assert(lb_tell(&l, END_START, 3, 90 * MIN) == 1);
        assert(lb_tell(&l, END_START, 2, 91 * MIN) == 1);
        assert(lb_tell(&l, END_END, 1, 100 * MIN) == 1);
        for (size_t i = 0; i < l.core.n_marks; i++) {
            const babb_mark *m = &l.core.marks[i];
    printf("MARK seq=%u boot=%u phase=%u stratum=%u cls=%u tick=%llu min=%u wall=%u inst=%u cite=%u '%s'\n",
                   (unsigned)m->seq, (unsigned)m->boot_id, m->phase, m->stratum, m->cls,
                   (unsigned long long)m->tick_occ, m->provided_min,
                   (unsigned)m->wall_epoch_min, (unsigned)m->instance, (unsigned)m->cite, m->assoc);
        }
        return 0;
    }
    /* wall time rides on the click; it never moves it */
    {
        static logbook w;
        static babb_journal wj;
        boot(&w, &wj, 9, 0);
        assert(!lb_genesis(&w, "MORGEN", 10));
        for (int g; (g = lb_open_next(&w, 10)) > 0;) {}
        assert(!lb_anchor(&w, 1440 * 100 + 600, 0, 5000, 45000)); /* 10:00:45 */
        assert(w.core.marks[w.core.n_marks - 1].tick_occ == 5000);
        assert(lb_clock(&w, 5000) == 600 && lb_clock(&w, 5000 + 14999) == 600);
        assert(lb_clock(&w, 5000 + 15000) == 601);
    }
    puts("logbook: all checks passed");
    return 0;
}
