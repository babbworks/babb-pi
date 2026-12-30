/* View model for 128x128 display: today framing (D-28 first step),
 * date/time, running/suspended, totals. Pixels are port's job. */
#ifndef VIEW_H
#define VIEW_H

#ifdef __cplusplus
extern "C" {
#endif
#include "../core/babb.h"
typedef struct {
    char line_date[24];   /* "2026-12-29" or "-- no anchor --" */
    char line_time[16];   /* "17:27:53" or "--:--:--" */
    char line_frame[24];  /* "TODAY" visual confirmation (D-28) */
    char line_state[32];  /* running class / suspended / rest choice */
    char line_totals[56]; /* work incl related, rest */
    int  today;           /* 1 framed today, 0 other/unknown */
    int  anchored;        /* wall time known via anchor */
} babb_view;
/* wall_minute_of_day <0 = unanchored. date/time strings supplied by
 * port from anchor estimate; view never invents wall time. */
void view_build(const babb_core *c, uint64_t eval_tick,
                const char *date_str, const char *time_str,
                int minute_of_day, int day_offset,
                const char *state_override, babb_view *out);
const char *babb_class_name(int cls);
#ifdef __cplusplus
}
#endif
#endif
