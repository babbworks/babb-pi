/* Babb PI next-iteration core. Portable C99, no heap, no Arduino.
 * Decisions: D-18 class at punch/facet corrects; D-19 six primaries;
 * D-21 excess/unused shown; D-22 related counts in work by method;
 * D-23 lap=begin-while-running; D-24 assembly; D-25/26 suspension;
 * D-27 REST/BREAK; D-28 session/day; D-29 tray; D-32 stub+lanes.
 * Not standardized STREAM wire format; profile-first (D-31). */
#ifndef BABB_H
#define BABB_H
#include <stdint.h>
#include <stddef.h>

typedef enum { BABB_WORK=0, BABB_LEARN, BABB_TEACH, BABB_RELATED,
               BABB_PAUSE, BABB_REST, BABB_CLASS_COUNT } babb_class;
typedef enum { BABB_ENACTED=0, BABB_REPORTED, BABB_PROJECTED } babb_stratum;
typedef enum { BABB_BEGIN=0, BABB_END, BABB_SUSPEND, BABB_RESUME,
               BABB_FACET, BABB_ASSEMBLY, BABB_DISPOSITION,
               BABB_ANCHOR, BABB_SESSION } babb_phase;
/* Priority lanes, highest first (D-32). */
typedef enum { LANE_BOUNDARY=0, LANE_DISPOSITION, LANE_ANCHOR,
               LANE_ASSEMBLY, LANE_MODEL, LANE_SYNC, LANE_COUNT } babb_lane;

#define BABB_MAX_MARKS 512
#define BABB_QUEUE_PER_LANE 16

typedef struct {
    uint32_t seq;            /* journal sequence, coordinator-assigned */
    uint64_t tick_occ;       /* occurrence: latched stable edge, monotonic ms */
    uint64_t tick_commit;    /* commit: when coordinator wrote it */
    uint32_t boot_id;
    uint32_t instance;       /* span instance id, 0 = none */
    uint32_t cite;           /* cited mark seq (assembly/facet/disposition) */
    uint8_t  cls;            /* babb_class */
    uint8_t  phase;          /* babb_phase */
    uint8_t  stratum;        /* babb_stratum */
    uint8_t  sanctioned;     /* BREAK claim (D-27) */
    uint16_t provided_min;   /* provided span minutes, 0 = none */
    char     assoc[8];       /* customer/job small identifier, "" = none */
} babb_mark;

/* Storage interface: stub-first (D-32). write_stub must land before
 * write_mark; a stub without its mark recovers as a typed gap. */
typedef struct {
    void *ctx;
    int (*write_stub)(void *ctx, uint32_t seq, uint64_t tick, uint32_t boot);
    int (*write_mark)(void *ctx, const babb_mark *m);
} babb_storage;

typedef struct { babb_mark mark; uint8_t lane; uint8_t used; } babb_intention;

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
} babb_core;

void babb_init(babb_core *c, uint32_t boot_id, babb_storage storage);
/* Submit intention; 0 ok, -1 loud refusal (queue full / journal full). */
int  babb_submit(babb_core *c, babb_lane lane, const babb_mark *m);
/* Write queued intentions in lane order, stub-first. Returns written. */
size_t babb_pump(babb_core *c, uint64_t tick_commit);

/* Convenience constructors: build + submit + pump immediately. */
uint32_t babb_punch_begin(babb_core *c, babb_class cls, uint64_t occ, uint64_t commit);
int babb_punch_end(babb_core *c, uint32_t instance, uint64_t occ, uint64_t commit);
/* Lap/switch: atomic end+begin pair, same occurrence tick (D-23). */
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
/* Reflect disposition pronouncement (D-26): reported, cites pause mark. */
int babb_disposition(babb_core *c, uint32_t instance, uint64_t effective_tick,
                     uint64_t commit);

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
#endif
