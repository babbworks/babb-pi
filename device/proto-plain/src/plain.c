#include "plain.h"
#include <string.h>

static void mark(plain *p, plain_verb v, int64_t ms, int told) {
    plain_mark *m = &p->marks[p->count % PLAIN_MARKS];
    m->ms = ms; m->verb = (uint8_t)v; m->kind = (uint8_t)p->kind;
    m->told = (uint8_t)told;
    p->count++;
}

static void start(plain *p, int64_t ms, int told) {
    if (p->ended) { p->floor_ms = p->end_ms; p->has_floor = 1; }
    p->ended = 0;
    p->start_ms = p->last_ms = ms; p->start_told = told; p->end_told = 0;
    p->state = ST_IN;
    mark(p, M_IN, ms, told);
}

static void finish(plain *p, int64_t ms, int told) {
    p->end_ms = ms; p->end_told = told; p->ended = 1;
    p->state = ST_OUT;
    p->chosen = 0;
    mark(p, M_OUT, ms, told);
}

void plain_offer(plain *p) {
    if (p->state == ST_OUT && !p->chosen && !p->keep_kind) p->kind = K_WORK;
}

void plain_press(plain *p, plain_event ev, int64_t ms) {
    if (ev == EV_BOTH) { p->held = !p->held; return; }
    if (p->held || (ev != EV_A && ev != EV_B)) return;
    switch (p->state) {
    case ST_OUT:
        /* the kind stays for the done screen, then offers plain work again */
        plain_offer(p);
        if (ev == EV_A) start(p, ms, 0);
        else { p->kind = (plain_kind)((p->kind + 1) % K_COUNT); p->chosen = 1; }
        break;
    case ST_IN:
        if (ev == EV_A) { mark(p, M_PAUSE, ms, 0); p->pause_ms = p->last_ms = ms; p->state = ST_PAUSED; }
        else finish(p, ms, 0);
        break;
    case ST_PAUSED:
        if (ev == EV_A) { mark(p, M_RESUME, ms, 0); p->last_ms = ms; p->state = ST_IN; }
        else finish(p, ms, 0);
        break;
    }
}

int plain_can_tell(const plain *p, plain_end end, int minutes, int64_t now) {
    int64_t back = (int64_t)minutes * 60000;
    if (p->held || minutes <= 0) return 0;
    if (end == END_END) {
        if (p->state == ST_OUT) return 0;
        return now - back > p->last_ms; /* after everything in this stretch */
    }
    if (p->state == ST_OUT)
        return !p->ended || now - back > p->end_ms;
    return !p->has_floor || p->start_ms - back > p->floor_ms;
}

int plain_tell(plain *p, plain_end end, int minutes, int64_t now) {
    if (!plain_can_tell(p, end, minutes, now)) return 0;
    int64_t back = (int64_t)minutes * 60000;
    if (end == END_END) finish(p, now - back, 1);
    else if (p->state == ST_OUT) {
        plain_offer(p);
        start(p, now - back, 1);
    } else {
        /* with no pause since, the corrected start is now the latest event */
        if (p->last_ms == p->start_ms) p->last_ms -= back;
        p->start_ms -= back; p->start_told = 1;
        mark(p, M_EARLIER, p->start_ms, 1);
    }
    return 1;
}

void plain_buttons_init(plain_buttons *b) {
    memset(b, 0, sizeof *b);
    b->first = -1;
}

plain_event plain_buttons_poll(plain_buttons *b, int a_down, int b_down, uint32_t ms) {
    int now[2] = { a_down, b_down };
    for (int i = 0; i < 2; i++) {
        if (now[i] != b->raw[i]) { b->raw[i] = now[i]; b->changed[i] = ms; }
        else if (b->down[i] != now[i] && ms - b->changed[i] >= DEBOUNCE_MS) {
            b->down[i] = now[i];
            if (now[i] && b->first < 0) { b->first = i; b->first_since = ms; }
        }
    }
    if (b->down[0] && b->down[1]) {
        if (!b->chord) { b->chord = 1; b->both_since = ms; }
        if (!b->fired && ms - b->both_since >= CHORD_MS) {
            b->fired = 1;
            return EV_BOTH;
        }
        return EV_NONE;
    }
    if (b->first >= 0 && !b->chord && !b->fired && b->down[b->first]
        && ms - b->first_since >= HOLD_ONE_MS) {
        b->fired = 1;
        return b->first == 0 ? EV_HOLD_A : EV_HOLD_B;
    }
    if (!b->down[0] && !b->down[1] && b->first >= 0) {
        plain_event ev = b->chord || b->fired ? EV_NONE : (b->first == 0 ? EV_A : EV_B);
        b->first = -1; b->chord = 0; b->fired = 0;
        return ev;
    }
    return EV_NONE;
}
