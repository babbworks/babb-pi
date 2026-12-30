#include "records.h"
#include <string.h>

/* Walk the marks, adding each worked segment clipped to [from, to]. */
typedef struct {
    int64_t from, to, seg, total;
    int running, unknown;
    int on_break;
    int64_t pause_at, brk;
} walk;

static void add(walk *w, int64_t a, int64_t b) {
    if (LB_UNKNOWN(a) || LB_UNKNOWN(b)) { w->unknown = 1; return; }
    if (a < w->from) a = w->from;
    if (b > w->to) b = w->to;
    if (b > a) w->total += b - a;
}

static void end_break(walk *w, int64_t t) {
    if (w->on_break && !LB_UNKNOWN(t) && !LB_UNKNOWN(w->pause_at)) {
        int64_t a = w->pause_at < w->from ? w->from : w->pause_at;
        if (t > w->to) t = w->to;
        if (t > a) w->brk += t - a;
    }
    w->on_break = 0;
}

/* Each stretch is followed by its own key, so stretches may overlap or sit
 * paused while another runs. Calls done() for each, oldest begin first. */
static void each(const logbook *l, int64_t from, int64_t to, int64_t now,
                 void (*done)(void *, const lb_record *), void *ctx) {
    static struct { lb_record r; walk w; uint32_t begin_seq; } s[LB_MAX_RECORDS];
    int n = 0;
    for (size_t i = 0; i < l->core.n_marks; i++) {
        const babb_mark *m = &l->core.marks[i];
        int64_t t;
        int told, k;
        if (m->phase == BABB_FACET && !strcmp(m->assoc, LB_BREAK)) {
            for (k = n - 1; k >= 0 && !(s[k].r.key == m->instance && s[k].r.open); k--) {}
            if (k >= 0 && s[k].r.paused) s[k].w.on_break = 1;
            continue;
        }
        if (!lb_read(l, m, &t, &told)) continue;
        if (m->phase == BABB_BEGIN) {
            if (n == LB_MAX_RECORDS) continue;
            memset(&s[n], 0, sizeof s[n]);
            s[n].w.from = from; s[n].w.to = to; s[n].w.seg = t; s[n].w.running = 1;
            s[n].r.start_ms = s[n].r.turned_ms = t; s[n].r.start_told = (uint8_t)told; s[n].r.open = 1;
            s[n].r.kind = (uint8_t)lb_kind(l, m);
            s[n].r.key = m->instance; s[n].begin_seq = m->seq;
            n++;
            continue;
        }
        for (k = n - 1; k >= 0 && !(s[k].r.key == m->instance && s[k].r.open); k--) {}
        if (k < 0) continue;
        lb_record *r = &s[k].r;
        walk *w = &s[k].w;
        if (m->phase == BABB_SUSPEND && w->running) {
            add(w, w->seg, t); w->running = 0; r->paused = 1; w->pause_at = t;
            if (!r->paused_once) r->first_pause_ms = t;
            r->paused_once = 1; r->turned_ms = t;
        } else if (m->phase == BABB_RESUME && !w->running) {
            end_break(w, t);
            w->seg = r->turned_ms = t; w->running = 1; r->paused = 0;
        } else if (m->phase == BABB_END || m->phase == BABB_DISPOSITION) {
            if (w->running) add(w, w->seg, t);
            r->ran_to_end = (uint8_t)w->running;
            end_break(w, t);
            w->running = 0;
            r->end_ms = t; r->end_told = (uint8_t)told; r->open = 0; r->paused = 0;
        } else if (m->phase == BABB_FACET) {
            const babb_mark *said = lb_report_of(l, m);
            const babb_mark *fix = lb_fix_of(l, m->instance, 'S');
            if (!said && m->cite != s[k].begin_seq) continue;
            if (fix && fix->seq > m->seq) continue; /* corrected since */
            int64_t earlier = r->start_ms - (int64_t)(said ? said : m)->provided_min * 60000;
            if (!r->paused_once) { w->seg = earlier; r->turned_ms = earlier; }
            else add(w, earlier, r->start_ms);
            r->start_ms = earlier; r->start_told = 1;
        }
    }
    for (int k = 0; k < n; k++) {
        if (s[k].w.running) add(&s[k].w, s[k].w.seg, now);
        else end_break(&s[k].w, now);
        s[k].r.break_ms = s[k].w.brk;
        s[k].r.worked_ms = s[k].w.unknown ? -1 : s[k].w.total;
        done(ctx, &s[k].r);
    }
}

typedef struct { lb_record *out; int n, max; } list;
static void collect(void *ctx, const lb_record *r) {
    list *s = (list *)ctx;
    if (s->n < s->max) s->out[s->n++] = *r;
}

int lb_records(const logbook *l, lb_record *out, int max, int64_t now) {
    list s = { out, 0, max };
    each(l, INT64_MIN, INT64_MAX, now, collect, &s);
    return s.n;
}

static void total(void *ctx, const lb_record *r) {
    lb_totals *t = (lb_totals *)ctx;
    t->break_ms += r->break_ms;
    if (r->worked_ms < 0) { t->unplaced++; return; }
    t->ms[r->kind] += r->worked_ms;
    if (r->start_told || r->end_told) t->told_ms += r->worked_ms;
}

int lb_today(const logbook *l, lb_totals *t, int64_t now) {
    memset(t, 0, sizeof *t);
    int minute = lb_clock(l, now);
    if (minute < 0) return 0;
    each(l, now - (int64_t)minute * 60000, now, now, total, t);
    return 1;
}
