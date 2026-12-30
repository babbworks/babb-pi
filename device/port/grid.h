/* Grid UI (Morgen 2026-12-29): small-identifier selection by
 * character grid + prefix search over known codes (customer numbers,
 * job letters). Host-testable state machine; 128x128 view model.
 * Gestures: L1 right, R1 down, L2 left, LHOLD select char,
 * RHOLD backspace, R2 confirm candidate, BOTH1 cancel,
 * BOTH_HOLD confirm prefix as-is. Confirm attaches assoc via tray. */
#ifndef GRID_H
#define GRID_H

#ifdef __cplusplus
extern "C" {
#endif
#include "gesture.h"
#define GRID_COLS 6
#define GRID_MAX_CODES 64
#define GRID_CODE_LEN 8
typedef enum { GRID_ACTIVE=0, GRID_CONFIRMED, GRID_CANCELLED } grid_result;
typedef struct {
    char codes[GRID_MAX_CODES][GRID_CODE_LEN]; unsigned n_codes;
    char prefix[GRID_CODE_LEN]; unsigned prefix_len;
    unsigned cursor;              /* index into char grid */
    grid_result result;
    char selected[GRID_CODE_LEN];
} babb_grid;
void grid_init(babb_grid*g,const char*const*codes,unsigned n);
void grid_gesture(babb_grid*g,gesture_kind k);
unsigned grid_candidates(const babb_grid*g,unsigned*idx,unsigned max);
typedef struct {
    char line_title[24]; char line_prefix[24];
    char line_cand[3][24];       /* top candidates, ">" = first */
    char line_grid[6][20];       /* char rows, [x] = cursor */
    int n_cand;
} grid_view;
void grid_view_build(const babb_grid*g,grid_view*out);
extern const char grid_chars[];
#ifdef __cplusplus
}
#endif
#endif
