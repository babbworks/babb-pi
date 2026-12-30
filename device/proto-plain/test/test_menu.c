#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "menu.h"
#include "records.h"

#define MIN 60000ll
static int nothing(void *c, uint32_t s, uint64_t t, uint32_t b) { (void)c; (void)s; (void)t; (void)b; return 0; }
static int nomark(void *c, const babb_mark *m) { (void)c; (void)m; return 0; }

int main(void) {
    menu m = {0};
    menu_press(&m, EV_A, 0); assert(m.v == V_HOME);        /* dots are not ours */
    menu_press(&m, EV_BOTH, 0); assert(m.v == V_RING && m.item == I_TODAY);
    menu_press(&m, EV_B, 0); menu_press(&m, EV_A, 0); assert(m.v == V_LIST);
    menu_press(&m, EV_A, 2); assert(m.filter == F_OPEN);    /* on the header */
    menu_press(&m, EV_A, 2); assert(m.filter == F_DONE);
    menu_press(&m, EV_B, 2); menu_press(&m, EV_A, 2); assert(m.v == V_RECORD && m.cursor == 1);
    menu_press(&m, EV_B, 2); assert(m.cursor == 2);
    menu_press(&m, EV_B, 2); assert(m.cursor == 1);
    menu_press(&m, EV_A, 2); assert(m.v == V_FIX); m.v = V_RECORD; /* fix leaves to here */
    menu_press(&m, EV_HOLD_A, 2); assert(m.v == V_LIST);
    menu_press(&m, EV_B, 2); menu_press(&m, EV_B, 2); assert(m.cursor == 0); /* wraps */
    menu_press(&m, EV_HOLD_B, 2); assert(m.v == V_RING);
    menu_press(&m, EV_B, 0); menu_press(&m, EV_B, 0);
    assert(m.item == I_LOCK && menu_press(&m, EV_A, 0) == 1 && m.v == V_HOME);
    menu_press(&m, EV_BOTH, 0); menu_press(&m, EV_BOTH, 0); assert(m.v == V_HOME);
    menu_press(&m, EV_BOTH, 0);
    for (int i = 0; i < I_SET; i++) menu_press(&m, EV_B, 0);
    assert(menu_press(&m, EV_A, 0) == 3 && m.v == V_HOME);   /* settings */

    static logbook l;
    babb_storage s = { 0, nothing, nomark };
    lb_init(&l, 1, s);
    assert(!lb_genesis(&l, "TEST", 0));
    while (lb_open_next(&l, 0) > 0) {}
    lb_totals t;
    assert(!lb_today(&l, &t, 0));                           /* no clock yet */
    assert(!lb_anchor(&l, 1440 * 100 + 600, 0, 0, 0));         /* 10:00 */
    assert(lb_press(&l, EV_A, 10 * MIN) == 1);              /* in 10:10 */
    assert(lb_press(&l, EV_A, 30 * MIN) == 1);              /* pause, 20 worked */
    assert(lb_press(&l, EV_A, 40 * MIN) == 1);              /* resume */
    assert(lb_tell(&l, END_START, 5, 41 * MIN) == 1);       /* began 10:05 */
    assert(lb_press(&l, EV_B, 50 * MIN) == 1);              /* out: 35 worked */
    lb_press(&l, EV_B, 51 * MIN);                           /* TEACH */
    assert(lb_press(&l, EV_A, 60 * MIN) == 1);              /* open */
    static lb_record r[LB_MAX_RECORDS];
    assert(lb_records(&l, r, LB_MAX_RECORDS, 70 * MIN) == 2);
    assert(r[0].worked_ms == 35 * MIN && r[0].start_told && !r[0].open);
    assert(r[1].open && r[1].kind == K_TEACH && r[1].worked_ms == 10 * MIN);
    assert(lb_today(&l, &t, 70 * MIN) && t.ms[K_WORK] == 35 * MIN);
    assert(t.ms[K_TEACH] == 10 * MIN && t.told_ms == 35 * MIN && !t.unplaced);
    /* only what falls after midnight counts */
    assert(!lb_anchor(&l, 1440 * 101 + 5, 0, 70 * MIN, 0));    /* now 00:05 */
    assert(lb_today(&l, &t, 70 * MIN) && t.ms[K_WORK] == 0 && t.ms[K_TEACH] == 5 * MIN);
    /* overlap: a second stretch while the first sits paused */
    static logbook o;
    lb_init(&o, 1, s);
    assert(!lb_genesis(&o, "TEST", 0));
    while (lb_open_next(&o, 0) > 0) {}
    uint32_t one = babb_punch_begin(&o.core, BABB_WORK, 10 * MIN, 0);
    assert(!babb_suspend(&o.core, one, 20 * MIN, 0));
    uint32_t two = babb_punch_begin(&o.core, BABB_TEACH, 25 * MIN, 0);
    assert(!babb_punch_end(&o.core, two, 40 * MIN, 0));
    assert(lb_records(&o, r, LB_MAX_RECORDS, 50 * MIN) == 2);
    assert(r[0].open && r[0].paused && r[0].worked_ms == 10 * MIN);
    assert(!r[1].open && r[1].worked_ms == 15 * MIN);
    assert(!babb_resume(&o.core, one, 50 * MIN, 0) && !babb_punch_end(&o.core, one, 60 * MIN, 0));
    assert(lb_records(&o, r, LB_MAX_RECORDS, 70 * MIN) == 2 && r[0].worked_ms == 20 * MIN);
    puts("menu and records: all checks passed");
    return 0;
}
