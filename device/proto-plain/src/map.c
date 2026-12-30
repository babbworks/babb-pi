#include "map.h"
#include <string.h>

static const int AGO[] = {0, 1, 2, 5, 10, 15, 30, 45, 60, 90, 120};
static const int LONG[] = {0, 5, 10, 15, 30, 45, 60};
#define LEN(a) (int)(sizeof a / sizeof a[0])

/* A break is taken at once: a length, if wanted, comes from HOW LONG. */
static int takes_value(uint8_t op) {
    return op != OP_QUICK_REST && op != OP_QUICK_BREAK && op != OP_KIND && op != OP_RESUME_AS && op != OP_PAUSE_BREAK && op != OP_BREAK
           && op < OP_FIX_START;
}

static int can(const logbook *l, uint8_t op, int v, int64_t now) {
    const plain *p = &l->p;
    int64_t at = now - (int64_t)v * 60000;
    switch (op) {
    case OP_IN_AGO: return v > 0 && plain_can_tell(p, END_START, v, now);
    case OP_PAUSE_AGO: return v > 0 && p->state == ST_IN && at > p->last_ms;
    case OP_OUT_AGO:
        if (!v) return p->state == ST_PAUSED;
        return plain_can_tell(p, END_END, v, now);
    case OP_PAUSE_LONG: return v > 0 && p->state == ST_IN;
    case OP_REST_LONG: /* a length still ahead */
        return v > 0 && p->state == ST_PAUSED && p->pause_ms + (int64_t)v * 60000 > now;
    default: return 1;
    }
}

/* The next value at or after index `from` that is possible, going round. */
static int value_from(const logbook *l, uint8_t op, int from, int *value, int64_t now) {
    int longs = op == OP_PAUSE_LONG || op == OP_REST_LONG;
    const int *set = longs ? LONG : AGO;
    int n = longs ? LEN(LONG) : LEN(AGO);
    for (int i = 0; i < n; i++) {
        int v = set[(from + i) % n];
        if (can(l, op, v, now)) { *value = v; return 1; }
    }
    return 0;
}

static int index_of(uint8_t op, int value) {
    int longs = op == OP_PAUSE_LONG || op == OP_REST_LONG;
    const int *set = longs ? LONG : AGO;
    for (int i = 0; i < (longs ? LEN(LONG) : LEN(AGO)); i++)
        if (set[i] == value) return i;
    return 0;
}

/* The length last used for a rest, or for a break, read from the log. */
static int usual(const logbook *l, int for_break) {
    int said = 0, is_break = 0, last[2] = {15, 30};
    for (size_t i = 0; i < l->core.n_marks; i++) {
        const babb_mark *m = &l->core.marks[i];
        if (m->phase == BABB_FACET && !strcmp(m->assoc, LB_REST)) said = m->provided_min;
        else if (m->phase == BABB_FACET && !strcmp(m->assoc, LB_BREAK)) is_break = 1;
        else if (m->phase == BABB_SUSPEND || m->phase == BABB_RESUME || m->phase == BABB_END) {
            if (said) last[is_break] = said;
            said = is_break = 0;
        }
    }
    if (said) last[is_break] = said; /* the pause still under way */
    return last[for_break];
}

/* A quick row, if its length is still ahead. */
static void offer_quick(map_sheet *s, const logbook *l, map_op op, int64_t now) {
    int v = usual(l, op == OP_QUICK_BREAK);
    if (l->p.state == ST_PAUSED && l->p.pause_ms + (int64_t)v * 60000 <= now) return;
    if (s->n >= MAP_ITEMS) return;
    s->items[s->n].op = (uint8_t)op;
    s->items[s->n].minutes = (uint16_t)v;
    s->n++;
}

static void offer(map_sheet *s, const logbook *l, map_op op, int kind, int64_t now) {
    int v;
    if (takes_value(op) && !value_from(l, op, 0, &v, now)) return;
    if (s->n < MAP_ITEMS) { s->items[s->n].op = (uint8_t)op; s->items[s->n].kind = (uint8_t)kind; s->n++; }
}

int map_open(map_sheet *s, const logbook *l, plain_event side, int64_t now) {
    memset(s, 0, sizeof *s);
    s->side = side;
    int left = side == EV_HOLD_A;
    if (l->p.held) return 0;
    if (l->p.state == ST_OUT) {
        if (left) offer(s, l, OP_IN_AGO, 0, now);
        else for (int k = 0; k < K_COUNT; k++) offer(s, l, OP_KIND, k, now);
    } else if (l->p.state == ST_IN) {
        if (left) {
            offer_quick(s, l, OP_QUICK_REST, now); /* first: a hold and a take */
            offer_quick(s, l, OP_QUICK_BREAK, now);
            offer(s, l, OP_PAUSE_LONG, 0, now);
            offer(s, l, OP_PAUSE_BREAK, 0, now);
            offer(s, l, OP_PAUSE_AGO, 0, now);
        } else offer(s, l, OP_OUT_AGO, 0, now);
    } else if (left) {
        if (!watch_is_break(l)) offer_quick(s, l, OP_QUICK_REST, now);
        offer_quick(s, l, OP_QUICK_BREAK, now);
        for (int k = 0; k < K_COUNT; k++)
            if (k != (int)l->p.kind) offer(s, l, OP_RESUME_AS, k, now);
        offer(s, l, OP_REST_LONG, 0, now);
        if (!watch_is_break(l)) offer(s, l, OP_BREAK, 0, now);
    } else offer(s, l, OP_OUT_AGO, 0, now);
    if (!s->n) return 0;
    s->acts = s->n;
    /* lists get their destinations, always in this order; a lone "when" does not */
    if (l->p.state != ST_OUT && left) {
        offer(s, l, OP_FIX_START, 0, now);
        offer(s, l, OP_TODAY, 0, now);
    } else if (l->p.state == ST_OUT && !left) {
        offer(s, l, OP_TODAY, 0, now);
        offer(s, l, OP_LIST, 0, now);
        offer(s, l, OP_LOCK, 0, now);
    }
    s->open = 1;
    if (s->n == 1 && takes_value(s->items[0].op)) { /* one way only: straight to when */
        s->choosing = 1;
        value_from(l, s->items[0].op, 0, &s->value, now);
    }
    return 1;
}

static uint32_t stretch(const logbook *l) { return l->instance; }

/* Say it (reported), then confirm it (enacted, citing what was said). */
static int told(logbook *l, babb_phase phase, const char *word, int minutes, int64_t now) {
    if (l->core.n_marks + 2 > BABB_MAX_MARKS) return -1;
    babb_mark said;
    memset(&said, 0, sizeof said);
    said.phase = BABB_FACET; said.stratum = BABB_REPORTED;
    said.instance = stretch(l); said.cls = lb_class_of(l->p.kind);
    said.tick_occ = (uint64_t)now; said.provided_min = (uint16_t)minutes;
    strncpy(said.assoc, word, sizeof said.assoc - 1);
    if (lb_put(l, LANE_DISPOSITION, &said, (uint64_t)now)) return -1;
    babb_mark ok = said;
    ok.phase = (uint8_t)phase; ok.stratum = BABB_ENACTED; ok.provided_min = 0;
    memset(ok.assoc, 0, sizeof ok.assoc);
    ok.cite = l->core.marks[l->core.n_marks - 1].seq;
    if (lb_put(l, LANE_BOUNDARY, &ok, (uint64_t)now)) return -1;
    lb_fold(l);
    return 0;
}

static int out_at_pause(logbook *l, int64_t now) {
    return told(l, BABB_END, LB_AT_PAUSE, (int)((now - l->p.pause_ms) / 60000), now);
}

static int write(logbook *l, map_item it, int value, int64_t now) {
    switch (it.op) {
    case OP_QUICK_REST:
    case OP_QUICK_BREAK:
        if (l->p.state == ST_IN && lb_press(l, EV_A, (uint64_t)now) != 1) return -1;
        if (it.op == OP_QUICK_BREAK && watch_break_set(l, now)) return -1;
        return watch_rest_set(l, it.minutes, now);
    case OP_IN_AGO: return lb_tell(l, END_START, value, (uint64_t)now) == 1 ? 0 : -1;
    case OP_KIND: l->p.kind = (plain_kind)it.kind; l->p.chosen = 1; return 0;
    case OP_PAUSE_LONG:
        if (lb_press(l, EV_A, (uint64_t)now) != 1) return -1;
        return watch_rest_set(l, value, now);
    case OP_PAUSE_BREAK:
        if (lb_press(l, EV_A, (uint64_t)now) != 1) return -1;
        return watch_break_set(l, now);
    case OP_PAUSE_AGO: return told(l, BABB_SUSPEND, "", value, now);
    case OP_OUT_AGO:
        if (!value) return out_at_pause(l, now);
        return lb_tell(l, END_END, value, (uint64_t)now) == 1 ? 0 : -1;
    case OP_RESUME_AS: /* this work ended when paused; the other starts now */
        if (l->core.n_marks + 3 > BABB_MAX_MARKS || out_at_pause(l, now)) return -1;
        l->p.kind = (plain_kind)it.kind; l->p.chosen = 1;
        return lb_press(l, EV_A, (uint64_t)now) == 1 ? 0 : -1;
    case OP_REST_LONG: return watch_rest_set(l, value, now);
    case OP_BREAK: return watch_break_set(l, now);
    default: return -1;
    }
}

map_result map_press(map_sheet *s, logbook *l, plain_event ev, int64_t now) {
    if (!s->open) return MAP_CLOSED;
    if (ev == EV_HOLD_A || ev == EV_HOLD_B) {
        if (s->choosing && s->n > 1) { s->choosing = 0; return MAP_STAY; }
        s->open = 0;
        return MAP_CLOSED;
    }
    if (ev != EV_A && ev != EV_B) return MAP_STAY;
    map_item it = s->items[s->at];
    if (ev == EV_B) {
        if (!s->choosing) s->at = (s->at + 1) % s->n;
        else value_from(l, it.op, index_of(it.op, s->value) + 1, &s->value, now);
        return MAP_STAY;
    }
    if (!s->choosing && takes_value(it.op)) {
        if (value_from(l, it.op, 0, &s->value, now)) s->choosing = 1;
        return MAP_STAY;
    }
    s->open = 0;
    if (it.op >= OP_FIX_START) return MAP_GO;
    if (takes_value(it.op) && !can(l, it.op, s->value, now)) return MAP_REFUSED; /* time moved on */
    return write(l, it, s->value, now) ? MAP_REFUSED : MAP_DONE;
}
