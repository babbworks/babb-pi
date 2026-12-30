/* Folds over the whole log for the list and totals screens. */
#ifndef RECORDS_H
#define RECORDS_H
#include "logbook.h"

#define LB_MAX_RECORDS 256

typedef struct {
    int64_t start_ms, end_ms; /* on this boot's clock */
    int64_t worked_ms;        /* pauses out; up to now if still open; -1 unknown */
    int64_t break_ms;         /* of the pauses, those claimed as breaks */
    uint8_t kind, start_told, end_told, open, paused;
    uint32_t key;
    uint8_t paused_once, ran_to_end; /* ran_to_end: closed while running */
    int64_t first_pause_ms;          /* only if paused_once */
    int64_t turned_ms;               /* the start, or the last pause or resume */
} lb_record;

/* Every stretch, oldest first. Returns how many. */
int lb_records(const logbook *l, lb_record *out, int max, int64_t now);

typedef struct {
    int64_t ms[K_COUNT]; /* worked today, by kind */
    int64_t told_ms;     /* of that, in stretches with a told end */
    int64_t break_ms;    /* breaks today, not part of ms */
    int unplaced;        /* stretches whose times cannot be placed */
} lb_totals;

/* Time since local midnight. Returns 0 if the clock is not known. */
int lb_today(const logbook *l, lb_totals *t, int64_t now);
/* The same totals over any window. */
void lb_span(const logbook *l, lb_totals *t, int64_t from, int64_t to, int64_t now);
#endif
