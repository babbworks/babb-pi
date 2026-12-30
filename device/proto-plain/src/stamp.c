#include "stamp.h"
#include <string.h>

enum { SAMPLE = 0, END = 1, BEGIN = 2, INSTANT = 3 };
#define ROLES_SOKM 0x1E /* a punch fills all four */

#define LEAD 0xC0 /* a fact with a header and nothing else */

/* Byte 2 bit 0 makes the lead byte and both header bytes even (gen-spec-2 13,
 * as v0.1d beta-one 4.1 defines it). */
static stamp_t make(const char *verb, int position, int phase) {
    stamp_t s = { verb, (uint8_t)position, (uint8_t)(phase << 6 | ROLES_SOKM) };
    unsigned odd = 0;
    for (unsigned v = LEAD << 16 | (unsigned)s.b1 << 8 | s.b2; v; v >>= 1) odd ^= v & 1;
    s.b2 |= (uint8_t)odd;
    return s;
}

static int is_word(const babb_mark *m, const char *word) {
    return m->phase == BABB_FACET && !strcmp(m->assoc, word);
}

/* A statement is a reported entry that nothing is cited by. */
static int said(const babb_mark *m) {
    return m->phase == BABB_FACET && m->stratum == BABB_REPORTED && !m->cite;
}

static int act_of(const babb_mark *m, stamp_t *out) {
    int told = m->stratum == BABB_REPORTED;
    switch (m->phase) {
    case BABB_BEGIN: *out = make(told ? "ACT" : "RESUME", told ? 96 : 32, BEGIN); return 1;
    case BABB_END:
    case BABB_DISPOSITION: *out = make(told ? "ACT" : "RESUME", told ? 96 : 32, END); return 1;
    case BABB_SUSPEND: *out = make(told ? "PAUSE" : "SUSPEND", told ? 97 : 33, INSTANT); return 1;
    case BABB_RESUME: *out = make(told ? "ACT" : "RESUME", told ? 96 : 32, INSTANT); return 1;
    case BABB_FACET: /* a confirmed correction, or a start moved earlier */
        if (m->cite && !m->assoc[0]) { *out = make("SUPERSEDE", 3, INSTANT); return 1; }
        return 0;
    default: return 0;
    }
}

int stamp_of(const logbook *l, size_t from, stamp_t out[2]) {
    const babb_mark *act = NULL, *word = NULL;
    stamp_t s;
    for (size_t i = from; i < l->core.n_marks; i++) {
        const babb_mark *m = &l->core.marks[i];
        /* the first time-moving entry is what the person did */
        if (!act && act_of(m, &s)) act = m;
        if (is_word(m, LB_STILL) || is_word(m, LB_REST) || is_word(m, LB_BREAK)) word = m;
    }
    if (act) {
        int n = 0;
        for (size_t i = from; i < l->core.n_marks; i++)
            if (said(&l->core.marks[i]) && l->core.marks[i].seq == act->cite)
                out[n++] = make("ACT", 96, INSTANT);
        act_of(act, &out[n]);
        return n + 1;
    }
    if (!word) return 0;
    if (is_word(word, LB_STILL)) out[0] = make("RESUME", 32, SAMPLE);
    else out[0] = make("SUSPEND", 33, is_word(word, LB_REST) ? INSTANT : SAMPLE);
    return 1;
}
