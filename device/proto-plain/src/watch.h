/* Things that fall due. Nothing here acts by itself: the device notices and
 * asks, and only a press writes. */
#ifndef WATCH_H
#define WATCH_H
#include "logbook.h"

/* Punched in, and nothing has been written on this stretch for `after_ms`. */
int watch_still_due(const logbook *l, int64_t after_ms, int64_t now);
/* "Yes, still working": a sample inside the stretch. 0 written, -1 refused. */
int watch_still_yes(logbook *l, int64_t now);

/* The length stated for the current pause in minutes; 0 if none. */
int watch_rest_minutes(const logbook *l);
/* State it (projected: an intention), counted from the pause. A later one
 * replaces it. -1 if not paused, already past, or refused. */
int watch_rest_set(logbook *l, int minutes, int64_t now);
/* Claim the current pause as a break. -1 if not paused or refused. */
int watch_break_set(logbook *l, int64_t now);
int watch_is_break(const logbook *l);
#endif
