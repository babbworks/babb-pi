/* UI v5 (2026-12-29): NASA telemetry layout, plain trades/farm
 * words. Spec: babb-pi-splashsheet/scenario-h-plain-v5.html (45
 * faces). NOW always, SELECTED (last selected kind), bold state
 * word top-right, family icon + section colour for anchoring.
 * Codes only on face by default; names not forbidden, not a
 * startup requirement (D-36 corrected). UI pack: words/layout
 * only, never mark meaning. Host-testable view-model; pixels in
 * firmware main.cpp. */
#ifndef UI_H
#define UI_H
#ifdef __cplusplus
extern "C" {
#endif
#include "../core/babb.h"
#include "gesture.h"
#include "icons.h"
typedef enum {
 UI_FACE_START_HOLD=1, UI_FACE_START_AUTO, UI_FACE_LAUNCH_NO_LOG,
 UI_FACE_MAKE_LOG, UI_FACE_LOG_MADE, UI_FACE_POWER_BACK,
 UI_FACE_WAKE, UI_FACE_SLEEP_IDLE, UI_FACE_SLEEP_RUNNING,
 UI_FACE_ARCHIVED, UI_FACE_UPDATED, UI_FACE_HOME_NO_CLOCK,
 UI_FACE_HOME_TODAY, UI_FACE_MENU, UI_FACE_COUNTING, UI_FACE_LAP,
 UI_FACE_HELD, UI_FACE_REST_OR_BREAK, UI_FACE_REST, UI_FACE_BREAK,
 UI_FACE_BREAK_OVER, UI_FACE_PICK_CODE, UI_FACE_TAG_WAITING,
 UI_FACE_CODES_READ, UI_FACE_TOTALS_TODAY, UI_FACE_TOTALS_CODE,
 UI_FACE_TOTALS_TAG, UI_FACE_TOTALS_COMBO, UI_FACE_MASTER_PICK,
 UI_FACE_MASTER_ALL, UI_FACE_MASTER_WEEK, UI_FACE_MASTER_MONTH,
 UI_FACE_NEARBY_LOOKING, UI_FACE_NEARBY_LIST, UI_FACE_NEARBY_ONE,
 UI_FACE_NEARBY_ASK, UI_FACE_NEARBY_WAITING, UI_FACE_NEARBY_ASKED,
 UI_FACE_NEARBY_GRANTED, UI_FACE_CLOSE_DAY, UI_FACE_DAY_CLOSED,
 UI_FACE_REOPEN_DAY, UI_FACE_CLOCK_SET, UI_FACE_NO_LOG,
 UI_FACE_LOG_FULL, UI_FACE_COUNT=45
} ui_face;
typedef enum { UI_ICON_MARK,UI_ICON_LOG,UI_ICON_POWER,UI_ICON_ARCHIVE,
 UI_ICON_UPDATE,UI_ICON_MOON,UI_ICON_HOME,UI_ICON_MENU,UI_ICON_PUNCH,
 UI_ICON_LAP,UI_ICON_HELD,UI_ICON_REST,UI_ICON_TAG,UI_ICON_CODE,
 UI_ICON_TOTALS,UI_ICON_NEARBY,UI_ICON_LOCK,UI_ICON_CLOCK,
 UI_ICON_FAULT } ui_icon;
#define UI_LINES 7
#define UI_LIST_MAX 72
#define UI_ITEM_LEN 20
/* One list grammar everywhere: R1 next, L1 prev, R-hold pick,
 * L-hold leave, both-single leave safely. */
typedef enum { UI_LIST_ACTIVE=0, UI_LIST_PICKED, UI_LIST_LEFT } ui_list_result;
typedef struct {
    char items[UI_LIST_MAX][UI_ITEM_LEN]; unsigned n, cursor;
    ui_list_result result;
} ui_list;
void ui_list_init(ui_list*l,const char*const*items,unsigned n);
void ui_list_gesture(ui_list*l,gesture_kind k);
typedef struct {
    int journal_ok, log_full, anchored, first_power, power_back;
    int archived, updated, sleeping, day_closed;
    const char *date_str;   /* "TUE 29 DEC" or NULL */
    const char *time_str;   /* "19:08" or NULL */
    uint64_t eval_tick;
    int selected_cls;       /* last selected kind, -1 none */
    const char *selected_code;
    unsigned punch_no;
    const char *last_punch; /* plain words or NULL */
    uint64_t rest_elapsed_ms; uint16_t rest_set_min; int rest_sanctioned;
    uint64_t tag_wait_left_ms;
    int totals_window;      /* 0 today 1 week 2 month 3 all */
} ui_context;
/* True-scale budget (lab): header state<=7 + bare time / rule /
 * one big / <=3 label-value rows / rule / hint<=20. Dense faces
 * (TODAY/totals/history/lists) use dense_rows: smooth font when
 * available, bitmap font1 fallback stated in firmware. */
#define UI_ROWS 3
#define UI_DENSE_ROWS 8
typedef enum { UI_TOKEN_NONE=0,UI_TOKEN_PUNCHED,UI_TOKEN_REPORTED,UI_TOKEN_PLANNED } ui_token;
typedef struct { char label[16]; char value[16]; int sym; /*-1 none, else ui_sym*/ ui_token token; } ui_row;
typedef struct {
    ui_face face; ui_icon icon; uint16_t color565;
    char header_time[8];    /* bare "19:08" or "--:--" */
    ui_row rows[UI_ROWS]; unsigned n_rows;
    ui_row dense_rows[UI_DENSE_ROWS]; unsigned n_dense; int dense;
    ui_token token; char token_label[16]; /* provenance column */
    char state[20];         /* bold top-right: READY/NO CLOCK/... */
    char now[24];           /* "NOW 19:08" or "NOW --:--" */
    char selected[28];      /* "SELECTED WORK" */
    char title[28];
    char big[24];           /* elapsed / time, largest type */
    char lines[UI_LINES][32];
    char hint[36];          /* gesture hint */
    ui_list list; int has_list;
    int bonjour_stub;       /* nearby faces: view-only, no radio yet */
} ui_model;
/* Build any of the 45 faces. list may be NULL (built-in items). */
void ui_build(ui_face face,const babb_core*c,const ui_context*ctx,
              const ui_list*list,ui_model*out);
const char *ui_face_name(ui_face f);
const char *ui_icon_name(ui_icon i);
/* Totals helpers (declared method): span durations by assoc code;
 * held never work; concurrent spans each count; corrections
 * (facet assoc) supersede. Returns rows written. */
typedef struct { char key[20]; uint64_t ms; } ui_total_row;
unsigned ui_totals_by_code(const babb_core*c,uint64_t eval,
                           ui_total_row*rows,unsigned max);
unsigned ui_totals_combo(const babb_core*c,uint64_t eval,
                         ui_total_row*rows,unsigned max);
/* Recent-first code list: last used first, then configured,
 * "-- none --" first, "new..." last (digit-wheel fallback owed). */
unsigned ui_code_list(const babb_core*c,const char*const*codes,
                      unsigned n_codes,char items[][UI_ITEM_LEN],
                      unsigned max);
void ui_fmt_dur(uint64_t ms,char*buf,unsigned cap); /* H:MM:SS */
#ifdef __cplusplus
}
#endif
#endif
