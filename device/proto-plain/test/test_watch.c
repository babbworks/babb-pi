#include <assert.h>
#include <stdio.h>
#include "watch.h"
#include "records.h"
#include "journal.h"

#define MIN 60000ll
static uint8_t flash[64 * 1024];

int main(void) {
    static logbook l;
    static lb_record r[LB_MAX_RECORDS];
    babb_journal j;
    bj_init(&j, flash, sizeof flash);
    lb_init(&l, 1, bj_storage(&j));
    assert(!lb_genesis(&l, "ABB", 1));
    while (lb_open_next(&l, 2) > 0) {}

    assert(!watch_still_due(&l, 120 * MIN, 500 * MIN));   /* out */
    assert(watch_still_yes(&l, 10) == -1 && watch_rest_set(&l, 5, 10) == -1);
    assert(lb_press(&l, EV_A, 100 * MIN) == 1);
    assert(!watch_still_due(&l, 120 * MIN, 219 * MIN));
    assert(watch_still_due(&l, 120 * MIN, 220 * MIN));
    assert(!watch_still_yes(&l, 221 * MIN));              /* answered */
    assert(!watch_still_due(&l, 120 * MIN, 340 * MIN));
    assert(watch_still_due(&l, 120 * MIN, 341 * MIN));
    lb_fold(&l);
    assert(l.p.state == ST_IN && l.p.start_ms == 100 * MIN); /* moves no time */

    assert(lb_press(&l, EV_A, 350 * MIN) == 1);           /* pause */
    assert(!watch_still_due(&l, 1, 900 * MIN) && !watch_rest_minutes(&l));
    assert(watch_rest_set(&l, 5, 356 * MIN) == -1);       /* already past */
    assert(!watch_rest_set(&l, 15, 356 * MIN) && watch_rest_minutes(&l) == 15);
    assert(!watch_rest_set(&l, 30, 357 * MIN) && watch_rest_minutes(&l) == 30);
    lb_fold(&l);
    assert(l.p.state == ST_PAUSED && l.p.pause_ms == 350 * MIN);
    assert(lb_press(&l, EV_A, 370 * MIN) == 1 && !watch_rest_minutes(&l));
    assert(lb_press(&l, EV_A, 380 * MIN) == 1 && !watch_rest_minutes(&l)); /* new pause */
    assert(lb_press(&l, EV_B, 390 * MIN) == 1);
    assert(lb_records(&l, r, LB_MAX_RECORDS, 400 * MIN) == 1);
    assert(r[0].worked_ms == 260 * MIN);                   /* 100-350, 370-380 */
    puts("watch: ok");
    return 0;
}
