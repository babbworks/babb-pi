/* The map of holds. A tap does the act; holding the same button does it
 * qualified: when, how long, or what kind. What is offered comes from the state
 * and from what the log allows, in a fixed order. Screens and tests both read
 * it from here. */
#ifndef MAP_H
#define MAP_H
#include "watch.h"

typedef enum {
    OP_QUICK_REST,  /* in or paused, hold left: rest for the usual length */
    OP_QUICK_BREAK, /*                          break for the usual length */
    OP_IN_AGO,      /* out,    hold left:  in, but earlier */
    OP_KIND,        /* out,    hold right: every kind */
    OP_PAUSE_LONG,  /* in,     hold left:  pause, for how long */
    OP_PAUSE_BREAK, /*                     pause, as a break */
    OP_PAUSE_AGO,   /*                     pause, from earlier */
    OP_OUT_AGO,     /* in or paused, hold right: out, earlier (0: at the pause) */
    OP_RESUME_AS,   /* paused, hold left:  go on as other work */
    OP_REST_LONG,   /*                     how long this rest is */
    OP_BREAK,       /*                     call this pause a break */
    /* below the bar: places to go; they write nothing */
    OP_FIX_START, OP_TODAY, OP_LIST, OP_LOCK
} map_op;

#define MAP_ITEMS 12
typedef struct { uint8_t op, kind; uint16_t minutes; } map_item; /* minutes: quick rows */

typedef struct {
    int open, choosing;       /* choosing: a value for the taken item */
    plain_event side;         /* EV_HOLD_A or EV_HOLD_B */
    map_item items[MAP_ITEMS];
    int n, at;
    int acts;                 /* items above the bar; the rest are destinations */
    int value;                /* minutes; 0 is "at the pause" */
} map_sheet;

/* MAP_GO: a destination was taken; it is items[at].op. */
typedef enum { MAP_STAY, MAP_CLOSED, MAP_DONE, MAP_REFUSED, MAP_GO } map_result;

/* 0 if this hold has nothing to offer now (the caller must say so). */
int map_open(map_sheet *s, const logbook *l, plain_event side, int64_t now);
/* A takes, B moves on; holding steps back. Only A can write. */
map_result map_press(map_sheet *s, logbook *l, plain_event ev, int64_t now);
#endif
