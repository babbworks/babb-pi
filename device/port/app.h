/* App: Mapping B gestures -> core (D-23/25/27/28). Host-testable.
 * L1 WORK/lap/end-toggle, L2 LEARN, Lhold TEACH, R1 PAUSE/resume,
 * R2 RELATED nest, Rhold REST selection (regular/BREAK, D-27),
 * both1 home/grid (tray close), both-hold session end/lock. */
#ifndef APP_H
#define APP_H

#ifdef __cplusplus
extern "C" {
#endif
#include "../core/babb.h"
#include "gesture.h"
#include "grid.h"
#include "ui.h"
#include "bonjour.h"
typedef enum { APP_NORMAL=0, APP_REST_SELECT, APP_HOME, APP_LOCKED,
 APP_CODE_LIST, APP_GRID=APP_CODE_LIST, APP_MENU, APP_TOTALS,
 APP_SLEEP, APP_DAY_CLOSE, APP_NEARBY, APP_START, APP_FACE,
 APP_LAP,        /* lap transient face, punch never gated */
 APP_TAG_WAIT,   /* tray open, tag countdown (D-29) */
 APP_HELD_OFFER, /* disposition offers, none forced (D-26) */
 APP_REST_SPAN,  /* provided-span selection (D-27) */
 APP_HISTORY,    /* TODAY instance list */
 APP_CORRECT,    /* code list correcting a cited punch */
 APP_DAY,        /* DAY layer: close/reopen/clock */
 APP_HELP,       /* HELP layer: legend/gestures/codes */
 /* Entry depth: ADD REPORTED (hollow, D-16) / ADD PLANNED
  * (dashed, future) kind->code->day->hour->min->length->save */
 APP_ADD_KIND, APP_ADD_CODE, APP_ADD_DAY, APP_ADD_HOUR,
 APP_ADD_MIN, APP_ADD_LEN, APP_ADD_CONFIRM,
 APP_NEW_CODE,   /* digit/letter wheel */
 APP_GENESIS,    /* birth ceremony, empty log only */
 APP_WAKE,       /* wake transient face */
 APP_EXPORT } app_mode; /* export/archive lifecycle */
/* Navigation law (docs/11): both-single opens MENU from the
 * punch layer (NORMAL/LAP/TAG_WAIT) and steps BACK one layer
 * everywhere else; L-hold is back in lists/faces too. Every
 * mode records its parent in nav_parent so back is visible
 * and deterministic; picking an action completes to NORMAL. */
#define APP_LAP_MS 1500
#define APP_TAG_MS 30000
typedef struct {
    babb_core *core;
    uint32_t running;      /* current instance, 0 none */
    int running_cls;
    uint32_t suspended;    /* held instance (D-25) */
    app_mode mode;
    uint64_t rest_occ;     /* latched REST selection occurrence */
    int session_open;
    babb_grid grid; /* legacy, superseded by code list (UI v5) */
    ui_list list; char codes[64][8]; unsigned n_codes;
    char selected_code[8]; int totals_window; int day_closed;
    int sleeping; uint64_t sleep_since; int started; ui_face face_view;
    uint64_t lap_until, tag_until; int rest_sanctioned;
    uint32_t correct_cite; /* punch seq a correction supersedes */
    app_mode nav_parent; unsigned nav_cursor; /* back target */
    uint64_t hist_eval; int journal_ok; /* 0: fault face, no punches */
    uint32_t hist_cite[UI_LIST_MAX]; unsigned hist_n;
    /* Last anchor placement (journal mark, replay-restored).
     * wall_epoch_min 0 = never anchored. Estimate is only valid
     * in anchor_boot: monotonic ticks do not cross boots, and
     * dead time is never invented. */
    /* Entry-in-progress (reported/planned) */
    int add_reported, add_cls, add_day_off, add_hour, add_min;
    uint16_t add_dur_min; char add_code[8];
    char add_when[20], add_len[12], add_note[20];
    /* Digit wheel */
    char wheel_code[8]; unsigned wheel_pos, wheel_idx;
    app_mode wheel_return; uint64_t wake_until;
    /* Boot/launch + lifecycle */
    ui_face boot_face; int export_done, archived, clock_requested;
    bonjour bj;
    uint32_t wall_epoch_min;
    int16_t tz_offset_min;
    uint64_t anchor_tick;   /* monotonic tick of anchor occurrence */
    uint32_t anchor_boot;
} babb_app;
void app_init(babb_app *a, babb_core *core);
/* After boot replay: derive running/suspended from recovered
 * marks. An instance left open by a previous boot is interrupted:
 * it comes back held (suspended), never silently running, so
 * resuming it is an explicit punch and the dead span is not
 * invented. */
void app_restore_state(babb_app *a);
/* Boot face selection after replay: genesis (empty log),
 * power-back (interrupted held), archived/updated flags set by
 * firmware, else legend first-use. Called by firmware setup. */
void app_boot(babb_app *a,int archived,int updated);
/* Serial EXPORT completed: lifecycle face + archive unlocked. */
void app_export_done(babb_app *a);
void app_set_codes(babb_app *a, const char *const *codes, unsigned n);
/* Handle committed gesture; occurrence tick is boundary (D-32). */
void app_gesture(babb_app *a, const gesture *g);
/* Time-driven transitions: lap transient expiry (-> tag wait
 * while tray open), tag countdown expiry (tray closes, D-29).
 * Returns 1 when mode changed and a redraw is owed. */
int app_tick(babb_app *a, uint64_t now_tick);
/* USB anchor: recorded as a BABB_ANCHOR journal mark carrying
 * wall_epoch_min (UTC minutes) + tz offset + minute-of-day, so
 * placement is evidence with provenance, not volatile state.
 * Returns anchor seq, or 0 on refusal. */
uint32_t app_usb_anchor(babb_app *a, uint64_t occ, uint64_t commit,
                        uint32_t wall_epoch_min, int tz_offset_min);
/* Current wall estimate from the anchor, same boot only.
 * Fills date "YYYY-MM-DD", time "HH:MM:SS", minute-of-day.
 * Returns 1 if anchored this boot, else 0 (re-anchor needed). */
int app_wall_estimate(const babb_app *a, uint64_t now_tick,
                      char *date, unsigned date_cap,
                      char *time, unsigned time_cap, int *minute_of_day);
const char *app_nav_path(const babb_app *a);
ui_face app_current_face(const babb_app *a,int journal_ok,int log_full);
void app_ui_context(const babb_app *a,uint64_t now_tick,int journal_ok,
                    int log_full,ui_context *ctx,char *date_buf,
                    char *time_buf);
int app_export_jsonl(const babb_app *a, char *buf, unsigned cap);
#ifdef __cplusplus
}
#endif
#endif
