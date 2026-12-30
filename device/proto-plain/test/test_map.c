#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "map.h"
#include "records.h"
#include "journal.h"

#define MIN 60000ll
#define SEC 1000ll
static uint8_t flash[64 * 1024];
static babb_journal j;
static logbook l;
static lb_record r[LB_MAX_RECORDS];

static void fresh(void) {
    memset(flash, 0, sizeof flash);
    bj_init(&j, flash, sizeof flash);
    lb_init(&l, 1, bj_storage(&j));
    assert(!lb_genesis(&l, "ABB", 1));
    while (lb_open_next(&l, 2) > 0) {}
}
static int records(int64_t now) { return lb_records(&l, r, LB_MAX_RECORDS, now); }

/* open a hold, move to the item, take it, move the value on, take it */
static map_result run(plain_event side, int item, int steps, int64_t now) {
    map_sheet s;
    assert(map_open(&s, &l, side, now));
    for (int i = 0; i < item; i++) assert(map_press(&s, &l, EV_B, now) == MAP_STAY);
    if (!s.choosing) {
        map_result x = map_press(&s, &l, EV_A, now);
        if (!s.open) return x;
    }
    for (int i = 0; i < steps; i++) assert(map_press(&s, &l, EV_B, now) == MAP_STAY);
    return map_press(&s, &l, EV_A, now);
}

int main(void) {
    map_sheet s;
    /* what each hold offers, state by state */
    fresh();
    assert(map_open(&s, &l, EV_HOLD_A, 100 * MIN) && s.choosing && s.items[0].op == OP_IN_AGO);
    assert(map_open(&s, &l, EV_HOLD_B, 100 * MIN) && !s.choosing && s.acts == 5 && s.n == 8);
    assert(lb_press(&l, EV_A, 100 * MIN) == 1);
    assert(map_open(&s, &l, EV_HOLD_A, 100 * MIN + SEC) && s.acts == 4); /* too soon for "earlier" */
    assert(!map_open(&s, &l, EV_HOLD_B, 100 * MIN + SEC));
    assert(map_open(&s, &l, EV_HOLD_A, 110 * MIN) && s.acts == 5 && s.items[4].op == OP_PAUSE_AGO);
    assert(lb_press(&l, EV_A, 110 * MIN) == 1);
    assert(map_open(&s, &l, EV_HOLD_A, 110 * MIN + SEC) && s.acts == 8 && s.n == 10);
    assert(s.items[8].op == OP_FIX_START && s.items[9].op == OP_TODAY);
    assert(s.items[0].op == OP_QUICK_REST && s.items[0].minutes == 15);   /* to start with */
    assert(s.items[1].op == OP_QUICK_BREAK && s.items[1].minutes == 30);
    assert(s.items[2].kind == K_TEACH && s.items[4].kind == K_RELATED && s.items[5].kind == K_TRAVEL
           && s.items[6].op == OP_REST_LONG && s.items[7].op == OP_BREAK);
    assert(map_open(&s, &l, EV_HOLD_B, 110 * MIN + SEC) && s.choosing && s.value == 0); /* never silent */

    /* looking and backing out writes nothing */
    size_t before = l.core.n_marks;
    map_open(&s, &l, EV_HOLD_A, 111 * MIN);
    for (int i = 0; i < 6; i++) map_press(&s, &l, EV_B, 111 * MIN); /* HOW LONG */
    map_press(&s, &l, EV_A, 111 * MIN); assert(s.choosing);
    assert(map_press(&s, &l, EV_HOLD_A, 111 * MIN) == MAP_STAY && !s.choosing);
    assert(map_press(&s, &l, EV_HOLD_B, 111 * MIN) == MAP_CLOSED && l.core.n_marks == before);

    /* a destination is reported, and writes nothing */
    map_open(&s, &l, EV_HOLD_A, 112 * MIN);
    for (int i = 0; i < 9; i++) map_press(&s, &l, EV_B, 112 * MIN);
    assert(map_press(&s, &l, EV_A, 112 * MIN) == MAP_GO && s.items[s.at].op == OP_TODAY);
    assert(l.core.n_marks == before);

    /* out at the pause, long after it */
    assert(run(EV_HOLD_B, 0, 0, 200 * MIN + 30 * SEC) == MAP_DONE);
    assert(records(300 * MIN) == 1 && !r[0].open && r[0].end_told);
    assert(r[0].end_ms == 110 * MIN && r[0].worked_ms == 10 * MIN && l.p.end_ms == 110 * MIN);

    /* a break chosen at the moment of pausing, with a length */
    fresh();
    assert(lb_press(&l, EV_A, 100 * MIN) == 1);
    assert(run(EV_HOLD_A, 3, 0, 160 * MIN) == MAP_DONE); /* BREAK with no length */
    assert(l.p.state == ST_PAUSED && watch_is_break(&l) && !watch_rest_minutes(&l));
    assert(run(EV_HOLD_A, 5, 1, 160 * MIN) == MAP_DONE); /* then HOW LONG: 5 -> 10 */
    assert(watch_is_break(&l) && watch_rest_minutes(&l) == 10);
    assert(records(175 * MIN) == 1 && r[0].break_ms == 15 * MIN && r[0].worked_ms == 60 * MIN);
    assert(lb_press(&l, EV_A, 180 * MIN) == 1 && !watch_is_break(&l));
    assert(records(200 * MIN) == 1 && r[0].break_ms == 20 * MIN && r[0].worked_ms == 80 * MIN);

    /* a plain rest is not a break until it is called one */
    assert(lb_press(&l, EV_A, 200 * MIN) == 1 && !watch_is_break(&l));
    assert(run(EV_HOLD_A, 7, 0, 205 * MIN) == MAP_DONE && watch_is_break(&l));
    assert(records(210 * MIN) == 1 && r[0].break_ms == 30 * MIN);

    /* go on as other work: this one ended at the pause, the other starts now */
    assert(run(EV_HOLD_A, 0, 0, 230 * MIN) == MAP_DONE); /* BREAK gone: TO TEACH leads */
    assert(records(240 * MIN) == 2 && r[0].end_ms == 200 * MIN && r[1].kind == K_TEACH);
    assert(r[1].start_ms == 230 * MIN && r[1].open && l.p.state == ST_IN && l.p.kind == K_TEACH);

    /* paused, from earlier */
    assert(run(EV_HOLD_A, 4, 2, 260 * MIN) == MAP_DONE); /* 1 -> 2 -> 5 minutes ago */
    assert(l.p.state == ST_PAUSED && l.p.pause_ms == 255 * MIN);

    /* out: the kinds, and in from earlier */
    assert(run(EV_HOLD_B, 0, 0, 270 * MIN) == MAP_DONE && l.p.state == ST_OUT);
    before = l.core.n_marks;
    assert(run(EV_HOLD_B, 2, 0, 280 * MIN) == MAP_DONE && l.p.kind == K_LEARN && l.core.n_marks == before);
    assert(run(EV_HOLD_A, 0, 2, 290 * MIN) == MAP_DONE && l.p.state == ST_IN && l.p.start_ms == 285 * MIN);
    assert(run(EV_HOLD_B, 0, 1, 299 * MIN) == MAP_DONE && l.p.end_ms == 297 * MIN);
    assert(!map_open(&s, &l, EV_HOLD_A, 297 * MIN + SEC)); /* no room before the last out */

    /* replaying the journal gives the same records */
    static babb_mark marks[BABB_MAX_MARKS];
    static lb_record was[LB_MAX_RECORDS];
    int n = records(300 * MIN);
    memcpy(was, r, sizeof r);
    babb_journal k;
    bj_init(&k, flash, sizeof flash);
    bj_recover(&k, j.len);
    unsigned m = bj_replay(&k, marks, BABB_MAX_MARKS);
    lb_init(&l, 1, bj_storage(&k));
    for (unsigned i = 0; i < m; i++) assert(!babb_replay_mark(&l.core, &marks[i]));
    lb_fold(&l);
    assert(records(300 * MIN) == n);
    for (int i = 0; i < n; i++)
        assert(r[i].start_ms == was[i].start_ms && r[i].end_ms == was[i].end_ms
               && r[i].worked_ms == was[i].worked_ms && r[i].break_ms == was[i].break_ms);
    /* the quick rows: a hold and a take */
    fresh();
    assert(lb_press(&l, EV_A, 100 * MIN) == 1);
    assert(run(EV_HOLD_A, 0, 0, 160 * MIN) == MAP_DONE);
    assert(l.p.state == ST_PAUSED && watch_rest_minutes(&l) == 15 && !watch_is_break(&l));
    assert(lb_press(&l, EV_A, 170 * MIN) == 1);
    assert(run(EV_HOLD_A, 1, 0, 200 * MIN) == MAP_DONE);
    assert(l.p.state == ST_PAUSED && watch_rest_minutes(&l) == 30 && watch_is_break(&l));
    assert(map_open(&s, &l, EV_HOLD_A, 201 * MIN) && s.items[0].op == OP_QUICK_BREAK);
    assert(s.items[1].op == OP_RESUME_AS); /* a break cannot go back to a rest */

    /* each row remembers the last length used for it */
    assert(lb_press(&l, EV_A, 240 * MIN) == 1 && lb_press(&l, EV_A, 250 * MIN) == 1);
    assert(run(EV_HOLD_A, 6, 1, 251 * MIN) == MAP_DONE && watch_rest_minutes(&l) == 10);
    assert(lb_press(&l, EV_A, 270 * MIN) == 1);
    assert(map_open(&s, &l, EV_HOLD_A, 280 * MIN));
    assert(s.items[0].minutes == 10 && s.items[1].minutes == 30);

    /* on a pause already under way the length counts from its start, and a
     * length already passed is not offered */
    assert(lb_press(&l, EV_A, 280 * MIN) == 1);
    assert(run(EV_HOLD_A, 0, 0, 285 * MIN) == MAP_DONE && l.p.pause_ms == 280 * MIN);
    assert(watch_rest_minutes(&l) == 10);
    assert(map_open(&s, &l, EV_HOLD_A, 295 * MIN) && s.items[0].op == OP_QUICK_BREAK);
    puts("map: ok");
    return 0;
}
