#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "stamp.h"
#include "watch.h"
#include "journal.h"

#define MIN 60000ll
static uint8_t flash[64 * 1024];
static babb_journal j;
static logbook l;
static stamp_t s[2];

static int is(const stamp_t *a, const char *verb, int b1, int b2) {
    unsigned odd = 0; /* lead 0xC0 is even, so the two bytes must be too */
    for (unsigned v = (unsigned)a->b1 << 8 | a->b2; v; v >>= 1) odd ^= v & 1;
    if (odd) return 0;
    return !strcmp(a->verb, verb) && a->b1 == b1 && a->b2 == b2;
}

int main(void) {
    bj_init(&j, flash, sizeof flash);
    lb_init(&l, 1, bj_storage(&j));
    size_t from = 0;
    assert(!lb_genesis(&l, "ABB", 1));
    while (lb_open_next(&l, 2) > 0) {}
    assert(stamp_of(&l, from, s) == 0); /* the opening is not stamped */

    from = l.core.n_marks;
    assert(lb_press(&l, EV_A, 100 * MIN) == 1);
    assert(stamp_of(&l, from, s) == 1 && is(&s[0], "RESUME", 32, 0x9E));

    from = l.core.n_marks;
    assert(lb_press(&l, EV_A, 110 * MIN) == 1);
    assert(stamp_of(&l, from, s) == 1 && is(&s[0], "SUSPEND", 33, 0xDE));

    from = l.core.n_marks;
    assert(!watch_rest_set(&l, 15, 111 * MIN));
    assert(stamp_of(&l, from, s) == 1 && is(&s[0], "SUSPEND", 33, 0xDE));

    from = l.core.n_marks;
    assert(lb_press(&l, EV_B, 120 * MIN) == 1);
    assert(stamp_of(&l, from, s) == 1 && is(&s[0], "RESUME", 32, 0x5E));

    /* a told time is two entries: the statement, then the act citing it */
    from = l.core.n_marks;
    assert(lb_tell(&l, END_END, 0, 121 * MIN) == 0);
    assert(lb_tell(&l, END_START, 5, 200 * MIN) == 1);
    assert(stamp_of(&l, from, s) == 2 && is(&s[0], "ACT", 96, 0xDE) && is(&s[1], "RESUME", 32, 0x9E));
    puts("stamp: ok");
    return 0;
}
