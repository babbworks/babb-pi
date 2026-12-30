#include <assert.h>
#include <stdio.h>
#include "plain.h"

static uint32_t t;
/* Hold the given levels for ms; return the events seen, last one wins. */
static plain_event run(plain_buttons *b, int a, int c, uint32_t ms) {
    plain_event seen = EV_NONE;
    for (uint32_t i = 0; i < ms; i++) {
        plain_event e = plain_buttons_poll(b, a, c, ++t);
        if (e != EV_NONE) { assert(seen == EV_NONE); seen = e; }
    }
    return seen;
}

int main(void) {
    plain p = {0};
    plain_press(&p, EV_B, 1); plain_press(&p, EV_B, 2);
    assert(p.kind == K_LEARN && p.count == 0);          /* cycling records nothing */
    for (int i = 2; i < K_COUNT; i++) plain_press(&p, EV_B, 3);
    assert(p.kind == K_WORK);
    plain_press(&p, EV_B, 4); plain_press(&p, EV_A, 5);
    assert(p.state == ST_IN && p.marks[0].verb == M_IN && p.marks[0].kind == K_TEACH);
    plain_press(&p, EV_A, 6); assert(p.state == ST_PAUSED);          /* A pauses */
    plain_press(&p, EV_A, 7); assert(p.state == ST_IN && p.kind == K_TEACH);
    plain_press(&p, EV_B, 8); assert(p.state == ST_OUT && p.marks[3].verb == M_OUT);
    plain_press(&p, EV_A, 9);                        /* next punch in is work again */
    assert(p.marks[4].kind == K_WORK);
    plain_press(&p, EV_A, 10); plain_press(&p, EV_B, 11);
    assert(p.state == ST_OUT && p.count == 7);
    plain_press(&p, EV_B, 11); assert(p.kind == K_TEACH);  /* cycling starts from work */
    for (int i = 1; i < K_COUNT; i++) plain_press(&p, EV_B, 11);
    assert(p.kind == K_WORK);
    plain_press(&p, EV_BOTH, 12); plain_press(&p, EV_A, 13); plain_press(&p, EV_B, 14);
    assert(p.held && p.count == 7 && p.kind == K_WORK);  /* held records nothing */
    plain_press(&p, EV_BOTH, 15); assert(!p.held);

    plain k = {0};
    k.keep_kind = 1;                                  /* the setting: same kind */
    plain_press(&k, EV_B, 1); plain_press(&k, EV_A, 2); plain_press(&k, EV_B, 3);
    plain_offer(&k); assert(k.state == ST_OUT && k.kind == K_TEACH);
    plain_press(&k, EV_A, 4); assert(k.state == ST_IN && k.kind == K_TEACH);
    plain_press(&k, EV_B, 5); k.keep_kind = 0;        /* back to WORK first */
    plain_offer(&k); assert(k.kind == K_WORK);

    plain_buttons b; plain_buttons_init(&b);
    assert(run(&b, 1, 0, 100) == EV_NONE);              /* fires on release only */
    assert(run(&b, 0, 0, 100) == EV_A);
    run(&b, 0, 1, 100); assert(run(&b, 0, 0, 100) == EV_B);
    run(&b, 1, 0, 5); assert(run(&b, 0, 0, 100) == EV_NONE);   /* bounce */
    /* half chord: A lands first, both held, B lifts first */
    run(&b, 1, 0, 40); assert(run(&b, 1, 1, 1200) == EV_BOTH);
    assert(run(&b, 1, 0, 100) == EV_NONE && run(&b, 0, 0, 100) == EV_NONE);
    /* short chord does nothing at all */
    run(&b, 0, 1, 40); run(&b, 1, 1, 200); run(&b, 0, 1, 100);
    assert(run(&b, 0, 0, 100) == EV_NONE);
    run(&b, 1, 0, 100); assert(run(&b, 0, 0, 100) == EV_A);    /* recovers */
    /* holds: fire once while down, and the release is silent */
    run(&b, 0, 0, 100);
    assert(run(&b, 1, 0, 1500) == EV_HOLD_A && run(&b, 0, 0, 100) == EV_NONE);
    assert(run(&b, 0, 1, 1500) == EV_HOLD_B && run(&b, 0, 0, 100) == EV_NONE);

    const int64_t MIN = 60000;
    plain q = {0};
    assert(!plain_tell(&q, END_END, 5, 0));                 /* nothing open */
    assert(plain_tell(&q, END_START, 30, 10 * MIN));        /* forgot to punch in */
    assert(q.state == ST_IN && q.start_told && q.start_ms == -20 * MIN);
    assert(!plain_can_tell(&q, END_END, 30, 10 * MIN));     /* not before the start */
    assert(plain_tell(&q, END_END, 5, 10 * MIN));           /* forgot to punch out */
    assert(q.state == ST_OUT && q.end_told && q.end_ms == 5 * MIN);
    assert(!plain_can_tell(&q, END_START, 10, 12 * MIN));   /* would overlap */
    assert(plain_can_tell(&q, END_START, 5, 12 * MIN));
    plain_press(&q, EV_A, 20 * MIN);
    assert(!q.start_told && q.has_floor && q.floor_ms == 5 * MIN);
    assert(!plain_can_tell(&q, END_START, 15, 20 * MIN));
    assert(plain_tell(&q, END_START, 10, 20 * MIN));        /* started earlier */
    assert(q.start_ms == 10 * MIN && q.start_told);
    assert(q.marks[(q.count - 1) % PLAIN_MARKS].verb == M_EARLIER);
    assert(q.marks[(q.count - 2) % PLAIN_MARKS].ms == 20 * MIN); /* kept */
    assert(!plain_can_tell(&q, END_END, 15, 22 * MIN));
    assert(plain_can_tell(&q, END_END, 5, 22 * MIN));
    plain r = {0};                        /* fix a start while paused */
    plain_press(&r, EV_A, 100 * MIN); plain_press(&r, EV_A, 110 * MIN);
    assert(plain_tell(&r, END_START, 30, 111 * MIN));
    assert(!plain_can_tell(&r, END_END, 5, 112 * MIN));   /* before the pause */
    assert(plain_can_tell(&r, END_END, 1, 112 * MIN));
    puts("plain: all checks passed");
    return 0;
}
