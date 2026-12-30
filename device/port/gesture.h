/* Gesture classifier: 8 gestures Mapping B (D-23), occurrence latched
 * at first stable press edge (D-32/#6). Host-testable, no Arduino. */
#ifndef GESTURE_H
#define GESTURE_H

#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>
typedef enum { G_NONE=0, G_L1, G_L2, G_LHOLD, G_R1, G_R2, G_RHOLD,
               G_BOTH1, G_BOTH_HOLD } gesture_kind;
typedef struct { gesture_kind kind; uint64_t tick_occ; uint64_t tick_commit; } gesture;
#define GEST_DEBOUNCE_MS 20
#define GEST_DOUBLE_MS 350
#define GEST_HOLD_MS 600
#define GEST_BOTH_MS 80
typedef struct {
    int down[2]; uint64_t edge_tick[2]; uint64_t last_edge[2];
    int pending_single[2]; uint64_t pending_occ[2]; uint64_t pending_until[2];
    int hold_fired[2]; int both_active; uint64_t both_occ; int both_hold_fired;
} gesture_classifier;
void gesture_init(gesture_classifier *g);
/* Feed raw button level change (btn 0=left GPIO0, 1=right GPIO47). */
void gesture_edge(gesture_classifier *g, int btn, int down, uint64_t tick);
/* Poll; returns 1 and fills out when a gesture commits. Occurrence is
 * the latched press edge, never the commit/poll tick. */
int gesture_poll(gesture_classifier *g, uint64_t now, gesture *out);
#ifdef __cplusplus
}
#endif
#endif
