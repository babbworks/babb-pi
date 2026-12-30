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
 UI_FACE_LOG_FULL, UI_FACE_LEGEND, UI_FACE_GESTURES,
 UI_FACE_ADD_ENTRY, /* reported hollow / planned dashed entry */
 UI_FACE_NEW_CODE,  /* digit/letter wheel */
 UI_FACE_GENESIS,   /* human-confirmation birth ceremony */
 UI_FACE_EXPORT,    /* export/archive lifecycle */
 UI_FACE_COUNT=51
} ui_face;
/* ui_icon is an index into UI_ICON_BITMAPS (icons.h). */
typedef ui_icon_id ui_icon;
#define UI_ICON_MARK IC_SEAL
#define UI_ICON_LOG IC_LOG_OK
#define UI_ICON_MOON IC_SLEEP
#define UI_ICON_PUNCH IC_SEAL
#define UI_ICON_HELD IC_WAITING
#define UI_ICON_REST IC_SLEEP
#define UI_ICON_FAULT IC_WARNING
/* Colour roles (audit 2026-12-29): one role, one colour, every
 * face. PRIMARY data/state/time/big; MUTED labels/hint/token
 * label/status; RULE hairlines; accent (color565) state word,
 * token, header icon, list cursor only. */
#define UI_COL_BG 0x0000
#define UI_COL_PRIMARY 0xFFFF
#define UI_COL_MUTED 0xAD55
#define UI_COL_RULE 0x52AA
/* Geometry budget, 128x128: header 2..18, rule 20, token row
 * 24..32, big centre 52 (font4 ~39..65), rows: big faces <=2
 * rows at y72 pitch16 (ends 104); plain faces <=3 rows y48
 * pitch16 (ends 96); list 4 items y42 pitch16 (ends 106);
 * dense 6 rows y36 pitch10 + summary y100 (ends 108);
 * rule 112, hint 119..127. Nothing crosses rule 112. */
#define UI_RULE_TOP 20
#define UI_TOKEN_Y 24
#define UI_BIG_CY 52
#define UI_ROWS_Y_BIG 72
#define UI_ROWS_Y 48
#define UI_ROW_PITCH 16
#define UI_LIST_Y 42
#define UI_DENSE_Y 36
#define UI_DENSE_PITCH 10
#define UI_RULE_BOTTOM 112
#define UI_HINT_MAX 20
#define UI_LINES 7
#define UI_LIST_MAX 72
#define UI_ITEM_LEN 20
/* One list grammar everywhere: R1 next, L1 prev, R-hold pick,
 * both-single / L-hold back one layer (docs/11). */
typedef enum { UI_LIST_ACTIVE=0, UI_LIST_PICKED, UI_LIST_LEFT } ui_list_result;
typedef struct {
    char items[UI_LIST_MAX][UI_ITEM_LEN]; int8_t icons[UI_LIST_MAX]; /*-1 none*/ unsigned n, cursor;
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
    const char *path;       /* visible back path HOME>MENU */
    /* Entry flow (ADD REPORTED/PLANNED): step + summary words */
    int entry_reported;     /* 1 reported hollow, 0 planned dashed */
    const char *entry_step; /* KIND/CODE/DAY/HOUR/MIN/LENGTH/SAVE */
    const char *entry_when; /* "TODAY 09:00" claimed start */
    const char *entry_len;  /* "60 MIN" */
    const char *entry_note; /* CLOCK NOT SET / IN FUTURE / IN PAST */
    const char *wheel_code; /* code built so far, "" = none */
    char wheel_char;        /* current wheel character */
    uint32_t now_wall_epoch_min; /* 0 = unanchored; window totals */
    int tz_offset_min;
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
    char status[20]; /* token-row right, font1: RUN x5 HELD x4 */
    char path[24];   /* breadcrumb, drawn token-row right */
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
/* Build any of the 51 faces. list may be NULL (built-in items). */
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
unsigned ui_totals_by_tag(const babb_core*c,uint64_t eval,
                          ui_total_row*rows,unsigned max);
unsigned ui_totals_combo(const babb_core*c,uint64_t eval,
                         ui_total_row*rows,unsigned max);
/* Recent-first code list: last used first, then configured,
 * "-- none --" first, "new..." last (digit-wheel fallback owed). */
unsigned ui_code_list(const babb_core*c,const char*const*codes,
                      unsigned n_codes,char items[][UI_ITEM_LEN],
                      unsigned max);
/* Wall-window totals: spans placed by claimed/anchored wall
 * start; window 0 today 1 week(Mon) 2 month 3 all. Unplaced
 * spans count only in ALL and are reported via *unplaced_ms. */
void ui_totals_window(const babb_core*c,uint64_t eval,int window,
                      uint32_t now_wall_epoch_min,int tz_offset_min,
                      uint64_t by_class_ms[BABB_CLASS_COUNT],
                      uint64_t *unplaced_ms);
void ui_fmt_dur(uint64_t ms,char*buf,unsigned cap); /* H:MM:SS */
#ifdef __cplusplus
}
#endif
#endif
