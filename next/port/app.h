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
typedef enum { APP_NORMAL=0, APP_REST_SELECT, APP_HOME, APP_LOCKED, APP_GRID } app_mode;
typedef struct {
    babb_core *core;
    uint32_t running;      /* current instance, 0 none */
    int running_cls;
    uint32_t suspended;    /* held instance (D-25) */
    app_mode mode;
    uint64_t rest_occ;     /* latched REST selection occurrence */
    int session_open;
    babb_grid grid;
} babb_app;
void app_init(babb_app *a, babb_core *core);
/* After boot replay: derive running/suspended from recovered
 * marks. An instance left open by a previous boot is interrupted:
 * it comes back held (suspended), never silently running, so
 * resuming it is an explicit punch and the dead span is not
 * invented. */
void app_restore_state(babb_app *a);
void app_set_codes(babb_app *a, const char *const *codes, unsigned n);
/* Handle committed gesture; occurrence tick is boundary (D-32). */
void app_gesture(babb_app *a, const gesture *g);
/* USB anchor/export stub: anchor mark + JSONL export to buffer.
 * Returns bytes written or -1. Anchor: host wall minute + source. */
int app_usb_anchor(babb_app *a, uint64_t occ, uint64_t commit, int wall_minute);
int app_export_jsonl(const babb_app *a, char *buf, unsigned cap);
#ifdef __cplusplus
}
#endif
#endif
