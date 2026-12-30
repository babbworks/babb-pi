/* Correcting a record. Nothing is edited: the new value is said (reported) and
 * confirmed (enacted, citing what was said), and folds read the latest one. */
#ifndef FIX_H
#define FIX_H
#include "records.h"

typedef enum { FX_START, FX_END, FX_KIND, FX_FIELDS } fix_field;
typedef enum { FIX_WHAT, FIX_VALUE, FIX_PREVIEW } fix_stage;
typedef enum { FIX_STAY, FIX_LEAVE, FIX_SAVED } fix_result;

typedef struct {
    uint32_t key; /* the stretch */
    fix_stage stage;
    fix_field field;
    int value;    /* minutes to move a time by, or the new kind */
    int failed;   /* the last save was refused */
} fixing;

/* For FX_START and FX_END `value` is minutes from the present value, earlier
 * being negative; for FX_KIND it is a plain_kind. */
int fix_can(const logbook *l, uint32_t key, fix_field f, int value, int64_t now);
/* Time worked if it were saved, -1 if unknown. Writes nothing. */
int64_t fix_worked(const logbook *l, uint32_t key, fix_field f, int value, int64_t now);
/* 0 written, -1 refused. */
int fix_write(logbook *l, uint32_t key, fix_field f, int value, int64_t now);
/* The record with this key; 0 if there is none. */
int fix_record(const logbook *l, uint32_t key, lb_record *out, int64_t now);

void fix_begin(fixing *x, const logbook *l, uint32_t key, int64_t now);
/* A takes, B moves on; holding one goes back a step. Only A on the preview writes. */
fix_result fix_press(fixing *x, logbook *l, plain_event ev, int64_t now);
#endif
