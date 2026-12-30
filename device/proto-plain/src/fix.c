#include "fix.h"
#include <string.h>

static const int DELTAS[] = {-1, -2, -5, -10, -15, -30, -45, -60, -90, -120,
                             1, 2, 5, 10, 15, 30, 45, 60, 90, 120};
#define NDELTAS (int)(sizeof DELTAS / sizeof DELTAS[0])

static lb_record all[LB_MAX_RECORDS];

/* Fills `all`; returns the index of the key, or -1. */
static int find(const logbook *l, uint32_t key, int *n, int64_t now) {
    *n = lb_records(l, all, LB_MAX_RECORDS, now);
    for (int i = 0; i < *n; i++)
        if (all[i].key == key) return i;
    return -1;
}

int fix_record(const logbook *l, uint32_t key, lb_record *out, int64_t now) {
    int n, i = find(l, key, &n, now);
    if (i < 0) return 0;
    *out = all[i];
    return 1;
}

int fix_can(const logbook *l, uint32_t key, fix_field f, int value, int64_t now) {
    int n, i = find(l, key, &n, now);
    if (i < 0) return 0;
    const lb_record *r = &all[i];
    if (f == FX_KIND) return value >= 0 && value < K_COUNT && value != r->kind;
    if (f == FX_END && r->open) return 0;
    int64_t was = f == FX_START ? r->start_ms : r->end_ms;
    if (LB_UNKNOWN(was) || !value) return 0;
    int64_t t = was + (int64_t)value * 60000;
    if (t > now) return 0;
    if (f == FX_START) {
        if (r->paused_once ? t >= r->first_pause_ms : !r->open && t >= r->end_ms) return 0;
        for (int k = 0; k < i; k++) /* not into an earlier stretch */
            if (!all[k].open && !LB_UNKNOWN(all[k].end_ms) && t < all[k].end_ms) return 0;
    } else {
        if (t <= r->turned_ms) return 0; /* after its start and any pause */
        for (int k = i + 1; k < n; k++)
            if (!LB_UNKNOWN(all[k].start_ms) && t > all[k].start_ms) return 0;
    }
    return 1;
}

int64_t fix_worked(const logbook *l, uint32_t key, fix_field f, int value, int64_t now) {
    lb_record r;
    if (!fix_record(l, key, &r, now)) return -1;
    if (r.worked_ms < 0 || f == FX_KIND) return r.worked_ms;
    int64_t move = (int64_t)value * 60000;
    if (f == FX_START) return r.worked_ms - move;
    return r.ran_to_end ? r.worked_ms + move : r.worked_ms;
}

/* The punch a time correction stands for. */
static const babb_mark *punch(const logbook *l, uint32_t key, fix_field f) {
    for (size_t i = 0; i < l->core.n_marks; i++) {
        const babb_mark *m = &l->core.marks[i];
        if (m->instance != key) continue;
        if (f == FX_START ? m->phase == BABB_BEGIN
                          : m->phase == BABB_END || m->phase == BABB_DISPOSITION) return m;
    }
    return NULL;
}

int fix_write(logbook *l, uint32_t key, fix_field f, int value, int64_t now) {
    lb_record r;
    if (!fix_can(l, key, f, value, now) || !fix_record(l, key, &r, now)) return -1;
    if (l->core.n_marks + 2 > BABB_MAX_MARKS) return -1;
    babb_mark said;
    memset(&said, 0, sizeof said);
    said.phase = BABB_FACET; said.stratum = BABB_REPORTED;
    said.instance = key; said.tick_occ = (uint64_t)now;
    said.cls = lb_class_of(f == FX_KIND ? (plain_kind)value : (plain_kind)r.kind);
    if (f == FX_KIND) strcpy(said.assoc, "K");
    else {
        const babb_mark *m = punch(l, key, f);
        if (!m) return -1;
        /* held as minutes from the punch itself, so a later fix replaces it */
        int64_t t = (f == FX_START ? r.start_ms : r.end_ms) + (int64_t)value * 60000;
        int64_t off = (t - lb_when(l, m)) / 60000;
        if (off > UINT16_MAX || off < -(int64_t)UINT16_MAX) return -1;
        said.assoc[0] = f == FX_START ? 'S' : 'E';
        said.assoc[1] = off < 0 ? '-' : '+';
        said.provided_min = (uint16_t)(off < 0 ? -off : off);
    }
    if (lb_put(l, LANE_DISPOSITION, &said, (uint64_t)now)) return -1;
    babb_mark ok = said;
    ok.stratum = BABB_ENACTED; ok.assoc[0] = ok.assoc[1] = 0; ok.provided_min = 0;
    ok.cite = l->core.marks[l->core.n_marks - 1].seq;
    if (lb_put(l, LANE_BOUNDARY, &ok, (uint64_t)now)) return -1;
    lb_fold(l);
    return 0;
}

/* The next value at or after `from` that may be saved, going round; 0 if none. */
static int next_value(const logbook *l, uint32_t key, fix_field f, int from,
                      int *value, int64_t now) {
    int n = f == FX_KIND ? K_COUNT : NDELTAS;
    for (int i = 0; i < n; i++) {
        int at = (from + i) % n, v = f == FX_KIND ? at : DELTAS[at];
        if (fix_can(l, key, f, v, now)) { *value = v; return 1; }
    }
    return 0;
}

static int position(fix_field f, int value) {
    if (f == FX_KIND) return value;
    for (int i = 0; i < NDELTAS; i++)
        if (DELTAS[i] == value) return i;
    return 0;
}

static void next_field(fixing *x, const logbook *l, int from, int64_t now) {
    int v;
    for (int i = 0; i < FX_FIELDS; i++) { /* kind can always be changed */
        x->field = (fix_field)((from + i) % FX_FIELDS);
        if (next_value(l, x->key, x->field, 0, &v, now)) return;
    }
}

void fix_begin(fixing *x, const logbook *l, uint32_t key, int64_t now) {
    memset(x, 0, sizeof *x);
    x->key = key;
    next_field(x, l, FX_START, now);
}

fix_result fix_press(fixing *x, logbook *l, plain_event ev, int64_t now) {
    if (ev == EV_HOLD_A || ev == EV_HOLD_B) {
        x->failed = 0;
        if (x->stage == FIX_WHAT) return FIX_LEAVE;
        x->stage = (fix_stage)(x->stage - 1);
        return FIX_STAY;
    }
    if (ev != EV_A && ev != EV_B) return FIX_STAY;
    if (x->stage == FIX_WHAT) {
        if (ev == EV_B) next_field(x, l, x->field + 1, now);
        else if (next_value(l, x->key, x->field, 0, &x->value, now)) x->stage = FIX_VALUE;
    } else if (x->stage == FIX_VALUE) {
        if (ev == EV_A) x->stage = FIX_PREVIEW;
        else next_value(l, x->key, x->field, position(x->field, x->value) + 1, &x->value, now);
    } else if (ev == EV_B) {
        x->failed = 0;
        x->stage = FIX_VALUE;
    } else {
        x->failed = fix_write(l, x->key, x->field, x->value, now) != 0;
        if (!x->failed) return FIX_SAVED;
    }
    return FIX_STAY;
}
