/* Babb PI next-iteration core. Portable C99, no heap, no Arduino.
 * Decisions: D-18 class at punch/facet corrects; D-19 six primaries;
 * D-21 excess/unused shown; D-22 related counts in work by method;
 * D-23 lap=begin-while-running; D-24 assembly; D-25/26 suspension;
 * D-27 REST/BREAK; D-28 session/day; D-29 tray; D-32 stub+lanes;
 * D-35 composite lap/switch mark (one mark, end+begin atomic).
 * Not standardized STREAM wire format; profile-first (D-31). */
#ifndef BABB_H
#define BABB_H

#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>
#include <stddef.h>

typedef enum { BABB_WORK=0, BABB_LEARN, BABB_TEACH, BABB_RELATED,
               BABB_PAUSE, BABB_REST,
               BABB_TRAVEL, /* appended: stored values do not move */
               BABB_CLASS_COUNT } babb_class;
typedef enum { BABB_ENACTED=0, BABB_REPORTED, BABB_PROJECTED } babb_stratum;
typedef enum { BABB_BEGIN=0, BABB_END, BABB_SUSPEND, BABB_RESUME,
               BABB_FACET, BABB_ASSEMBLY, BABB_DISPOSITION,
               BABB_ANCHOR, BABB_SESSION,
               BABB_LAP /* D-35 composite: instance ends, instance2
                           begins, cls = successor class, same tick */
               } babb_phase;
/* Priority lanes, highest first (D-32). */
typedef enum { LANE_BOUNDARY=0, LANE_DISPOSITION, LANE_ANCHOR,
               LANE_ASSEMBLY, LANE_MODEL, LANE_SYNC, LANE_COUNT } babb_lane;

#ifndef BABB_MAX_MARKS /* a build with more memory may raise it */
#define BABB_MAX_MARKS 512
#endif
#define BABB_QUEUE_PER_LANE 16

typedef struct {
    uint32_t seq;            /* journal sequence, coordinator-assigned */
    uint64_t tick_occ;       /* occurrence: latched stable edge, monotonic ms */
    uint64_t tick_commit;    /* commit: when coordinator wrote it */
    uint32_t boot_id;
    uint32_t instance;       /* span instance id, 0 = none;
                                LAP: the ending instance */
    uint32_t instance2;      /* LAP only: successor instance id */
    uint32_t cite;           /* cited mark seq (assembly/facet/disposition) */
    uint8_t  cls;            /* babb_class */
    uint8_t  phase;          /* babb_phase */
    uint8_t  stratum;        /* babb_stratum */
    uint8_t  sanctioned;     /* BREAK claim (D-27) */
    uint16_t provided_min;   /* provided span minutes, 0 = none */
    char     assoc[8];       /* code only, never a name (D-36); "" = none */
    uint32_t wall_epoch_min; /* ANCHOR only: wall time, minutes since
                                Unix epoch (UTC); 0 = none */
    int16_t  tz_offset_min;  /* ANCHOR only: local offset from UTC, min */
} babb_mark;

/* Storage interface: stub-first (D-32). write_stub must land before
 * write_mark; a stub without its mark recovers as a typed gap. */
typedef struct {
    void *ctx;
    int (*write_stub)(void *ctx, uint32_t seq, uint64_t tick, uint32_t boot);
    int (*write_mark)(void *ctx, const babb_mark *m);
} babb_storage;

typedef struct { babb_mark mark; uint8_t lane; uint8_t used; uint32_t order; } babb_intention;

typedef struct {
    babb_mark marks[BABB_MAX_MARKS];
    size_t    n_marks;
    uint32_t  next_seq, next_instance, boot_id;
    babb_intention queue[LANE_COUNT][BABB_QUEUE_PER_LANE];
    babb_storage storage;
    uint32_t  tray_seq;      /* punch open in tray, 0 = closed (D-29) */
    int       session_open;
    int       day_boundary_min; /* declared, minutes after midnight (D-28) */
    uint32_t  refusals;      /* loud overflow refusals (D-32) */
    uint64_t  now_ms;        /* coordinator clock, monotonic ms;
                                set via babb_set_now / pump commit */
    unsigned  model_rate_per_min; /* designer default 6, 0 = mute */
    uint64_t  model_stamps[60];   /* accepted model submits, ring */
    unsigned  model_stamp_n;      /* total accepted (ring index) */
    uint32_t  rate_refusals; /* loud model rate-limit refusals */
    uint32_t  next_queue_order;
} babb_core;

void babb_init(babb_core *c, uint32_t boot_id, babb_storage storage);
/* Boot recovery: append a recovered journal mark WITHOUT writing
 * storage. Advances next_seq/next_instance past it. Returns -1
 * when the in-RAM mark table is full (export/archive first).
 * Caller must also raise next_seq past any gap-stub seq the
 * journal reports (journal max_seq), so gap identities are
 * never reused. */
int babb_replay_mark(babb_core *c, const babb_mark *m);
/* Coordinator clock for rate limiting; monotonic, never moves back. */
void babb_set_now(babb_core *c, uint64_t now_ms);
/* Submit intention; 0 ok, -1 loud refusal (queue full / journal full /
 * model rate limit). Model lane limited to model_rate_per_min
 * accepted submits per rolling 60 s of coordinator clock. */
int  babb_submit(babb_core *c, babb_lane lane, const babb_mark *m);
int  babb_submit_at(babb_core *c, babb_lane lane, const babb_mark *m,
                    uint64_t now_ms);
/* Write queued intentions in lane order, stub-first. Returns written. */
size_t babb_pump(babb_core *c, uint64_t tick_commit);

/* Convenience constructors: build + submit + pump immediately. */
uint32_t babb_punch_begin(babb_core *c, babb_class cls, uint64_t occ, uint64_t commit);
int babb_punch_end(babb_core *c, uint32_t instance, uint64_t occ, uint64_t commit);
/* Lap/switch: ONE composite mark (D-35), end+begin same tick,
 * pair-or-neither under power death (single stub+mark write). */
uint32_t babb_lap(babb_core *c, uint32_t instance, babb_class cls,
                  uint64_t occ, uint64_t commit);
int babb_suspend(babb_core *c, uint32_t instance, uint64_t occ, uint64_t commit);
int babb_resume (babb_core *c, uint32_t instance, uint64_t occ, uint64_t commit);
/* REST selection (D-27): sanctioned=1 is BREAK. */
uint32_t babb_rest(babb_core *c, int sanctioned, uint16_t provided_min,
                   uint64_t occ, uint64_t commit);
/* Projected assembly (D-24); returns seq to cite from punch. */
uint32_t babb_assembly(babb_core *c, babb_class cls, const char *assoc);
uint32_t babb_punch_citing(babb_core *c, babb_class cls, uint32_t assembly_seq,
                           uint64_t occ, uint64_t commit);
/* Tray facet (D-29): only while tray open; -1 if closed (reflect path). */
int babb_tray_facet(babb_core *c, const char *assoc, uint16_t provided_min);
void babb_tray_close(babb_core *c); /* screen sleep / home */
/* Correction (D-18): reported facet citing the punch seq it
 * supersedes; latest facet for a cite wins in folds/totals.
 * assoc "" clears the code. Never edits the cited mark. */
int babb_correct_assoc(babb_core *c, uint32_t cite_seq, const char *assoc,
                       uint64_t occ, uint64_t commit);
/* Reflect disposition pronouncement (D-26): reported, cites pause mark. */
int babb_disposition(babb_core *c, uint32_t instance, uint64_t effective_tick,
                     uint64_t commit);
/* Reported/planned span entry (D-16/D-28): ONE atomic BEGIN mark
 * carrying stratum (REPORTED hollow / PROJECTED dashed), claimed
 * wall start (epoch min UTC + tz), provided_min = duration, assoc
 * code. tick_occ is the monotonic entry tick (ordering/commit
 * evidence); claimed time lives in wall fields, never invented
 * from ticks. Reported spans count in folds (make up a missed
 * punch, labelled); planned spans never count and never run.
 * Returns instance id, 0 on refusal. */
/* Session marks (phase SESSION): provided_min codes the act --
 * 0 genesis (human-confirmed birth of the log), 1 day closed,
 * 2 day reopened (reported), 3 archive summary checkpoint.
 * Genesis is written once, only on an empty log, only by the
 * ceremony gesture; it grants nothing by itself. */
#define BABB_SESSION_GENESIS 0
#define BABB_SESSION_CLOSE 1
#define BABB_SESSION_REOPEN 2
#define BABB_SESSION_ARCHIVE 3
int babb_session_mark(babb_core *c, uint16_t act, babb_stratum stratum,
                      uint64_t occ, uint64_t commit);
int babb_genesis(babb_core *c, uint64_t occ, uint64_t commit);
uint32_t babb_entry_span(babb_core *c, babb_stratum stratum,
                         babb_class cls, const char *assoc,
                         uint32_t wall_epoch_min, int tz_offset_min,
                         uint16_t duration_min,
                         uint64_t occ, uint64_t commit);

/* Folds: declared methods over marks. Durations from occurrence ticks. */
typedef struct {
    uint64_t by_class_ms[BABB_CLASS_COUNT];
    uint64_t work_incl_related_ms; /* D-22 method */
    uint64_t excess_ms, unused_ms; /* D-21 shown, books opt-in */
    uint64_t run_ms, actor_ms, wall_ms;
    unsigned peak;
    unsigned open_instances, suspended_instances;
} babb_totals;
void babb_fold(const babb_core *c, uint64_t eval_tick, babb_totals *out);
/* Today framing (D-28): is wall minute-of-day inside declared day? */
int babb_is_today(const babb_core *c, int minute_of_day, int day_offset);
#ifdef __cplusplus
}
#endif
#endif
