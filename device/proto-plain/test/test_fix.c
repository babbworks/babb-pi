#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "fix.h"
#include "journal.h"

#define MIN 60000ll
static uint8_t flash[64 * 1024];

static int count(logbook *l, lb_record *r, int64_t now) {
    return lb_records(l, r, LB_MAX_RECORDS, now);
}

int main(void) {
    static logbook l;
    static lb_record r[LB_MAX_RECORDS];
    babb_journal j;
    bj_init(&j, flash, sizeof flash);
    lb_init(&l, 1, bj_storage(&j));
    assert(!lb_genesis(&l, "ABB", 1));
    while (lb_open_next(&l, 2) > 0) {}

    /* two stretches: 100-160 min, then 200-260 with a pause 220-230 */
    assert(lb_press(&l, EV_A, 100 * MIN) == 1 && lb_press(&l, EV_B, 160 * MIN) == 1);
    assert(lb_press(&l, EV_A, 200 * MIN) == 1 && lb_press(&l, EV_A, 220 * MIN) == 1);
    assert(lb_press(&l, EV_A, 230 * MIN) == 1 && lb_press(&l, EV_B, 260 * MIN) == 1);
    int64_t now = 300 * MIN;
    assert(count(&l, r, now) == 2 && r[0].worked_ms == 60 * MIN && r[1].worked_ms == 50 * MIN);
    uint32_t a = r[0].key, b = r[1].key;

    /* what cannot be: overlapping a neighbour, crossing a pause, the future */
    assert(!fix_can(&l, b, FX_START, -45, now));  /* 155 is inside the first */
    assert(fix_can(&l, b, FX_START, -30, now));
    assert(!fix_can(&l, b, FX_START, 30, now));   /* past its own pause */
    assert(!fix_can(&l, b, FX_END, -30, now));    /* 230 is the resume */
    assert(!fix_can(&l, a, FX_END, 45, now));     /* 205 is inside the second */
    assert(!fix_can(&l, b, FX_END, 60, now));     /* later than now */
    assert(!fix_can(&l, a, FX_KIND, K_WORK, now) && fix_can(&l, a, FX_KIND, K_TEACH, now));

    size_t before = l.core.n_marks;
    int64_t preview = fix_worked(&l, b, FX_START, -10, now);
    assert(preview == 60 * MIN && l.core.n_marks == before); /* a preview writes nothing */
    assert(!fix_write(&l, b, FX_START, -10, now));
    assert(l.core.n_marks == before + 2);                    /* said, then confirmed */
    count(&l, r, now);
    assert(r[1].start_ms == 190 * MIN && r[1].start_told && r[1].worked_ms == preview);
    assert(l.p.start_ms == 190 * MIN && l.p.start_told);     /* the main screen follows */

    /* a second correction replaces the first; it does not add to it */
    assert(!fix_write(&l, b, FX_START, 5, now));
    count(&l, r, now);
    assert(r[1].start_ms == 195 * MIN && r[1].worked_ms == 55 * MIN);

    preview = fix_worked(&l, a, FX_END, -15, now);
    assert(!fix_write(&l, a, FX_END, -15, now));
    assert(!fix_write(&l, a, FX_KIND, K_LEARN, now));
    count(&l, r, now);
    assert(r[0].end_ms == 145 * MIN && r[0].end_told && r[0].worked_ms == preview);
    assert(r[0].kind == K_LEARN && r[1].kind == K_WORK);
    assert(l.p.floor_ms == 145 * MIN);

    /* everything survives a restart from the journal */
    static babb_mark marks[BABB_MAX_MARKS];
    babb_journal k;
    bj_init(&k, flash, sizeof flash);
    bj_recover(&k, j.len);
    unsigned n = bj_replay(&k, marks, BABB_MAX_MARKS);
    static logbook again;
    lb_init(&again, 1, bj_storage(&k));
    for (unsigned i = 0; i < n; i++) assert(!babb_replay_mark(&again.core, &marks[i]));
    lb_fold(&again);
    static lb_record s[LB_MAX_RECORDS];
    assert(count(&again, s, now) == 2 && !memcmp(&s[0].start_ms, &r[0].start_ms, sizeof s[0].start_ms));
    assert(s[0].end_ms == r[0].end_ms && s[1].start_ms == r[1].start_ms && s[0].kind == K_LEARN);

    /* the screen flow: back out at every step without writing */
    before = l.core.n_marks;
    fixing f;
    fix_begin(&f, &l, b, now);
    assert(f.stage == FIX_WHAT && f.field == FX_START);
    assert(fix_press(&f, &l, EV_B, now) == FIX_STAY && f.field == FX_END);
    assert(fix_press(&f, &l, EV_A, now) == FIX_STAY && f.stage == FIX_VALUE && f.value == -1);
    assert(fix_press(&f, &l, EV_A, now) == FIX_STAY && f.stage == FIX_PREVIEW);
    assert(fix_press(&f, &l, EV_B, now) == FIX_STAY && f.stage == FIX_VALUE);
    assert(fix_press(&f, &l, EV_HOLD_A, now) == FIX_STAY && f.stage == FIX_WHAT);
    assert(fix_press(&f, &l, EV_HOLD_B, now) == FIX_LEAVE && l.core.n_marks == before);
    fix_begin(&f, &l, b, now);
    fix_press(&f, &l, EV_A, now); fix_press(&f, &l, EV_A, now);
    assert(fix_press(&f, &l, EV_A, now) == FIX_SAVED && l.core.n_marks == before + 2);

    /* an open stretch has no end to fix */
    assert(lb_press(&l, EV_A, 310 * MIN) == 1);
    count(&l, r, 320 * MIN);
    assert(!fix_can(&l, r[2].key, FX_END, -1, 320 * MIN));
    assert(!fix_write(&l, r[2].key, FX_START, -5, 320 * MIN));
    assert(l.p.start_ms == 305 * MIN);

    puts("fix: ok");
    return 0;
}
