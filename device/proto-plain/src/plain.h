/* Plain two-switch time logic. No hardware here. Times are milliseconds since
 * boot, signed: a told time can fall before it. */
#ifndef PLAIN_H
#define PLAIN_H
#include <stdint.h>

typedef enum { ST_OUT, ST_IN, ST_PAUSED } plain_state;
typedef enum { K_WORK, K_TEACH, K_LEARN, K_RELATED, K_TRAVEL, K_COUNT } plain_kind;
typedef enum { EV_NONE, EV_A, EV_B, EV_BOTH, EV_HOLD_A, EV_HOLD_B } plain_event;
typedef enum { M_IN, M_OUT, M_PAUSE, M_RESUME, M_EARLIER } plain_verb;
typedef enum { END_START, END_END } plain_end;

typedef struct { int64_t ms; uint8_t verb, kind, told; } plain_mark;

#define PLAIN_MARKS 128
typedef struct {
    plain_state state;
    plain_kind kind;
    int chosen;               /* kind picked since the last punch out */
    int held;                 /* hold screen: presses record nothing */
    int keep_kind;            /* setting: after OUT offer the same kind, not WORK */
    /* the current stretch, or the last one once out */
    int64_t start_ms, end_ms, pause_ms;
    int64_t last_ms;          /* latest thing that happened in it */
    int start_told, end_told;
    int ended;                /* a stretch has been closed, at end_ms */
    int64_t floor_ms;         /* end of the stretch before this one */
    int has_floor;
    plain_mark marks[PLAIN_MARKS]; /* ring: newest overwrite oldest */
    uint32_t count;           /* total marks made */
} plain;

/* While out with nothing picked, the kind on offer is the one a punch in
 * records: WORK, or with keep_kind the last one. */
void plain_offer(plain *p);

void plain_press(plain *p, plain_event ev, int64_t ms);

/* Say, after the fact, that the start or end was `minutes` earlier. Returns 0
 * and changes nothing if that is not possible. Nothing is overwritten: a
 * corrected start is a further mark. */
int plain_can_tell(const plain *p, plain_end end, int minutes, int64_t now);
int plain_tell(plain *p, plain_end end, int minutes, int64_t now);

/* Raw button levels in, one event out. A button fires on release, or as a hold
 * if kept down; if both were ever down together neither fires alone. */
#define DEBOUNCE_MS 20u
#define HOLD_ONE_MS 800u
#define CHORD_MS 1000u
typedef struct {
    int raw[2], down[2];
    uint32_t changed[2], first_since, both_since;
    int first, chord, fired;
} plain_buttons;

void plain_buttons_init(plain_buttons *b);
plain_event plain_buttons_poll(plain_buttons *b, int a_down, int b_down, uint32_t ms);
#endif
