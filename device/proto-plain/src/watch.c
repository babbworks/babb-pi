#include "watch.h"
#include <string.h>

/* The latest entry of the open stretch: the last sign of a person. */
static const babb_mark *latest(const logbook *l) {
    for (size_t i = l->core.n_marks; i-- > 0;)
        if (l->core.marks[i].instance == l->instance) return &l->core.marks[i];
    return NULL;
}

int watch_still_due(const logbook *l, int64_t after_ms, int64_t now) {
    if (l->p.state != ST_IN || !l->instance) return 0;
    const babb_mark *m = latest(l);
    if (!m) return 0;
    int64_t t = lb_when(l, m);
    return !LB_UNKNOWN(t) && now - t >= after_ms;
}

static int note(logbook *l, babb_stratum stratum, const char *word, int minutes,
                int64_t now) {
    babb_mark m;
    memset(&m, 0, sizeof m);
    m.phase = BABB_FACET; m.stratum = (uint8_t)stratum;
    m.instance = l->instance; m.cls = lb_class_of(l->p.kind);
    m.tick_occ = (uint64_t)now; m.provided_min = (uint16_t)minutes;
    strncpy(m.assoc, word, sizeof m.assoc - 1);
    return lb_put(l, LANE_DISPOSITION, &m, (uint64_t)now);
}

int watch_still_yes(logbook *l, int64_t now) {
    if (l->p.state != ST_IN || !l->instance) return -1;
    return note(l, BABB_ENACTED, LB_STILL, 0, now);
}

/* The latest `word` said about the current pause, or NULL. */
static const babb_mark *said_of_pause(const logbook *l, const char *word) {
    if (l->p.state != ST_PAUSED) return NULL;
    for (size_t i = l->core.n_marks; i-- > 0;) {
        const babb_mark *m = &l->core.marks[i];
        if (m->instance != l->instance) continue;
        if (m->phase == BABB_SUSPEND) return NULL; /* said before this pause */
        if (m->phase == BABB_FACET && !strcmp(m->assoc, word)) return m;
    }
    return NULL;
}

int watch_rest_minutes(const logbook *l) {
    const babb_mark *m = said_of_pause(l, LB_REST);
    return m ? m->provided_min : 0;
}

int watch_is_break(const logbook *l) { return said_of_pause(l, LB_BREAK) != NULL; }

int watch_break_set(logbook *l, int64_t now) {
    if (l->p.state != ST_PAUSED) return -1;
    return watch_is_break(l) ? 0 : note(l, BABB_ENACTED, LB_BREAK, 0, now);
}

int watch_rest_set(logbook *l, int minutes, int64_t now) {
    if (l->p.state != ST_PAUSED || minutes <= 0) return -1;
    if (l->p.pause_ms + (int64_t)minutes * 60000 <= now) return -1;
    return note(l, BABB_PROJECTED, LB_REST, minutes, now);
}
