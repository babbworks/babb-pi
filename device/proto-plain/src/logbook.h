/* The plain screens over the real log. Every write is an intention to the core
 * sequencer (babb_submit / babb_pump); screen state is a fold of what was
 * written, never a second record. */
#ifndef LOGBOOK_H
#define LOGBOOK_H
#include "babb.h"
#include "plain.h"

#define NAME_MAX_LEN 7 /* the mark's assoc field holds seven and a NUL */

/* The opening, grouped as STREAM's four relations. The grouping is this
 * device's way of walking it; in STREAM the terms form one genesis act. */
typedef enum { G_IN = 1, G_IS, G_MAY, G_TO } lb_group;
typedef enum {
    T_BOUNDARY = 1, T_BOARD,                                  /* in  */
    T_WORK, T_TEACH, T_LEARN, T_UNIT,                         /* is  */
    T_ACTIONS, T_EXPIRY,                                      /* may */
    T_PURPOSE, T_REASON, T_HORIZON, T_REVIEW, T_PACE, T_SUSPEND, /* to */
    T_OPENED,                                                 /* complete */
    /* declared later: ids are stored in entries, so new ones go on the end */
    T_RELATED, T_TRAVEL                                       /* is  */
} lb_term;
typedef struct { uint8_t id, group; const char *value; } lb_opening;
extern const lb_opening LB_OPENING[];
extern const int LB_OPENING_N;

/* SESSION act beyond the core's 0..3: one opening term. The mark's cite holds
 * the term id and assoc its value. */
#define LB_SESSION_TERM 6

/* FACET entries that move no time: a sample that someone is still at work, and
 * a stated rest length. */
#define LB_STILL "STILL"
#define LB_REST "REST"
#define LB_BREAK "BREAK" /* this pause is claimed as a break */
/* A statement that the stretch ended when it was paused. */
#define LB_AT_PAUSE "ATP"

typedef enum { LB_EMPTY, LB_OPENING_NOW, LB_READY } lb_stage;

typedef struct {
    babb_core core;
    plain p;          /* folded from core.marks, plus screen-only state */
    uint32_t instance;/* the open stretch */
    uint32_t begin_seq;
    /* Where the rarely needed entries are, so a long log is not reread for each
     * one. Entries are only ever added, so this is extended, never rebuilt. */
    uint32_t indexed, n_fix, n_anchor;
    uint16_t fix_at[BABB_MAX_MARKS], anchor_at[BABB_MAX_MARKS];
} logbook;

void lb_init(logbook *l, uint32_t boot_id, babb_storage storage);
/* Recompute p from the marks, with times on this boot's millisecond clock. */
void lb_fold(logbook *l);
lb_stage lb_stage_of(const logbook *l);
const char *lb_owner(const logbook *l);

/* Genesis first (0 written, -1 refused), then the terms one at a time.
 * lb_open_next returns the group just written, 0 when nothing is left, -1 if
 * refused; lb_next_group says which group it would write. */
int lb_genesis(logbook *l, const char *owner, uint64_t now);
int lb_next_group(const logbook *l);
int lb_open_next(logbook *l, uint64_t now);
/* The anchor keeps the true click; into_ms says how far into that minute the
 * wall clock was, so times read back to the second. */
int lb_anchor(logbook *l, uint32_t utc_min, int tz_min, uint64_t now, uint32_t into_ms);

/* 1 written, 0 nothing to write, -1 the sequencer refused (state unchanged). */
int lb_press(logbook *l, plain_event ev, uint64_t now);
int lb_tell(logbook *l, plain_end end, int minutes, uint64_t now);

/* A told time is two entries: a statement (reported, changes nothing by itself)
 * and the enacted entry that confirms it by citing it. This gives the time a
 * mark stands for and whether it was told; 0 if the mark moves nothing. */
int lb_read(const logbook *l, const babb_mark *m, int64_t *t, int *told);
/* The statement a mark confirms, or NULL. */
const babb_mark *lb_report_of(const logbook *l, const babb_mark *m);

/* The latest confirmed correction of a stretch's 'S'tart, 'E'nd or 'K'ind: the
 * confirming mark, or NULL. */
const babb_mark *lb_fix_of(const logbook *l, uint32_t key, char field);
/* A stretch's kind, from its begin mark or a later correction. */
plain_kind lb_kind(const logbook *l, const babb_mark *begin);
uint8_t lb_class_of(plain_kind k);
/* The one door to the sequencer. */
int lb_put(logbook *l, babb_lane lane, const babb_mark *m, uint64_t now);

/* A time from an earlier boot with no clock: ordered, but not placeable. */
#define LB_UNKNOWN(t) ((t) < INT64_MIN / 8)
/* A mark's entry time on this boot's clock. */
int64_t lb_when(const logbook *l, const babb_mark *m);
/* Wall time of a fold time, as local minutes of the day; -1 if unknown. */
int lb_clock(const logbook *l, int64_t ms);
#endif
