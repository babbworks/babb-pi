#include <assert.h>
#include <stdio.h>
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
    assert(lb_genesis(&l, "", 10) && lb_open_next(&l, 10) == -1 && lb_anchor(&l, 100, 0, 10));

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
    assert(!lb_anchor(&l, 600, -300, 1000));             /* 10:00 UTC, UTC-5 */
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
    assert(lb_tell(&l, END_START, 5, 30 * MIN) == 1);
    assert(l.p.start_told && l.p.start_ms == (int64_t)(5 * MIN));

    size_t len = j.len;
    boot(&l, &j, 2, len);                                /* open across power-off */
    assert(l.p.state == ST_IN && l.p.kind == K_TEACH && l.p.start_told);
    assert(lb_stage_of(&l) == LB_READY && !strcmp(lb_owner(&l), "MORGEN"));
    assert(lb_clock(&l, l.p.start_ms) == -1);            /* no anchor this boot yet */
    assert(!lb_anchor(&l, 660, -300, 1000));             /* an hour later */
    assert(lb_clock(&l, l.p.start_ms) >= 0);
    assert(lb_tell(&l, END_END, 10, 20 * MIN) == 1);
    assert(l.p.state == ST_OUT && l.p.end_told && l.p.end_ms == (int64_t)(10 * MIN));

    len = j.len;
    boot(&l, &j, 3, len);
    assert(l.p.state == ST_OUT && l.p.ended);
    puts("logbook: all checks passed");
    return 0;
}
