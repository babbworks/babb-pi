#include "babb.h"
#include <string.h>

void babb_init(babb_core *c, uint32_t boot_id, babb_storage storage) {
    memset(c, 0, sizeof *c);
    c->boot_id = boot_id; c->storage = storage;
    c->next_seq = 1; c->next_instance = 1;
    c->model_rate_per_min = 6; /* designer default */
    c->day_boundary_min = 0;
}

int babb_replay_mark(babb_core *c, const babb_mark *m) {
    if (c->n_marks >= BABB_MAX_MARKS) return -1;
    c->marks[c->n_marks++] = *m;
    if (m->seq >= c->next_seq) c->next_seq = m->seq + 1;
    if (m->instance >= c->next_instance)
        c->next_instance = m->instance + 1;
    if (m->instance2 >= c->next_instance)
        c->next_instance = m->instance2 + 1;
    c->tray_seq = 0; /* tray never survives a boot (D-29) */
    return 0;
}

static const uint8_t lane_bound[LANE_COUNT] = {8, 8, 4, 16, 16, 4};
static size_t queued_count(const babb_core *c) {
    size_t n = 0; int lane; size_t i;
    for (lane = 0; lane < LANE_COUNT; lane++)
        for (i = 0; i < BABB_QUEUE_PER_LANE; i++)
            if (c->queue[lane][i].used) n++;
    return n;
}
static size_t lane_queued(const babb_core *c, babb_lane lane) {
    size_t n = 0, i;
    for (i = 0; i < BABB_QUEUE_PER_LANE; i++)
        if (c->queue[lane][i].used) n++;
    return n;
}
void babb_set_now(babb_core *c, uint64_t now_ms) {
    if (now_ms > c->now_ms) c->now_ms = now_ms; /* monotonic */
}
static int model_rate_ok(babb_core *c) {
    unsigned i, in_window = 0, kept = c->model_stamp_n < 60
                                      ? c->model_stamp_n : 60;
    if (!c->model_rate_per_min) return 0; /* 0 = model mute */
    for (i = 0; i < kept; i++) {
        uint64_t t = c->model_stamps[i];
        if (t <= c->now_ms && c->now_ms - t < 60000u) in_window++;
    }
    return in_window < c->model_rate_per_min;
}
int babb_submit_at(babb_core *c, babb_lane lane, const babb_mark *m,
                   uint64_t now_ms) {
    babb_set_now(c, now_ms);
    return babb_submit(c, lane, m);
}
int babb_submit(babb_core *c, babb_lane lane, const babb_mark *m) {
    size_t i;
    if (lane == LANE_MODEL && !model_rate_ok(c)) {
        c->refusals++; c->rate_refusals++; return -1; /* loud */
    }
    if (lane < 0 || lane >= LANE_COUNT ||
        c->n_marks + queued_count(c) >= BABB_MAX_MARKS ||
        lane_queued(c, lane) >= lane_bound[lane]) {
        c->refusals++; return -1;
    }
    for (i = 0; i < BABB_QUEUE_PER_LANE; i++)
        if (!c->queue[lane][i].used) {
            c->queue[lane][i].mark = *m;
            c->queue[lane][i].lane = (uint8_t)lane;
            c->queue[lane][i].used = 1;
            c->queue[lane][i].order = c->next_queue_order++;
            if (lane == LANE_MODEL)
                c->model_stamps[c->model_stamp_n++ % 60] = c->now_ms;
            return 0;
        }
    c->refusals++; return -1; /* loud refusal, never silent drop (D-32) */
}

static int write_one(babb_core *c, babb_mark *m, uint64_t commit) {
    /* Reserve seq before stub: a landed stub's gap identity is never
     * reused by the next mark, even if this write then fails. */
    m->seq = c->next_seq++; m->tick_commit = commit; m->boot_id = c->boot_id;
    if (c->storage.write_stub &&
        c->storage.write_stub(c->storage.ctx, m->seq, m->tick_occ, m->boot_id))
        return -1;
    if (c->storage.write_mark && c->storage.write_mark(c->storage.ctx, m))
        return -1; /* stub stands: recovers as typed gap (D-32) */
    if (c->n_marks >= BABB_MAX_MARKS) return -1;
    c->marks[c->n_marks++] = *m;
    return 0;
}

size_t babb_pump(babb_core *c, uint64_t commit) {
    size_t written = 0;
    babb_set_now(c, commit);
    for (;;) {
        int lane; size_t i, best_i = 0; int found = 0;
        /* Re-scan lanes after every intention: a boundary intention
         * submitted during a lower-lane write pre-empts the rest of
         * that lane (never mid-intention). FIFO within a lane. */
        for (lane = 0; lane < LANE_COUNT && !found; lane++) {
            uint32_t best_order = UINT32_MAX;
            for (i = 0; i < BABB_QUEUE_PER_LANE; i++)
                if (c->queue[lane][i].used &&
                    c->queue[lane][i].order < best_order) {
                    best_order = c->queue[lane][i].order;
                    best_i = i; found = 1;
                }
            if (found) {
                babb_mark m = c->queue[lane][best_i].mark;
                c->queue[lane][best_i].used = 0;
                if (write_one(c, &m, commit) != 0)
                    return written; /* stop: preserve remaining queue/order */
                written++;
                if (lane == LANE_BOUNDARY) c->tray_seq = m.seq;
            }
        }
        if (!found) return written;
    }
}

static babb_mark mk(babb_class cls, babb_phase ph, uint64_t occ) {
    babb_mark m; memset(&m, 0, sizeof m);
    m.cls = (uint8_t)cls; m.phase = (uint8_t)ph;
    m.stratum = BABB_ENACTED; m.tick_occ = occ; return m;
}
static int mark_present(const babb_core *c, size_t from, uint8_t phase,
                        uint32_t instance, uint64_t occ) {
    size_t i;
    for (i = from; i < c->n_marks; i++)
        if (c->marks[i].phase == phase && c->marks[i].instance == instance &&
            c->marks[i].tick_occ == occ) return 1;
    return 0;
}
static uint32_t begin_common(babb_core *c, babb_mark m, uint64_t commit) {
    size_t from = c->n_marks;
    m.instance = c->next_instance++;
    if (babb_submit(c, LANE_BOUNDARY, &m)) return 0;
    babb_pump(c, commit);
    return mark_present(c, from, BABB_BEGIN, m.instance, m.tick_occ)
               ? m.instance : 0;
}
uint32_t babb_punch_begin(babb_core *c, babb_class cls, uint64_t occ, uint64_t commit) {
    return begin_common(c, mk(cls, BABB_BEGIN, occ), commit);
}
uint32_t babb_rest(babb_core *c, int sanctioned, uint16_t provided_min,
                   uint64_t occ, uint64_t commit) {
    babb_mark m = mk(BABB_REST, BABB_BEGIN, occ);
    m.sanctioned = sanctioned ? 1 : 0; m.provided_min = provided_min;
    return begin_common(c, m, commit);
}
uint32_t babb_punch_citing(babb_core *c, babb_class cls, uint32_t assembly_seq,
                           uint64_t occ, uint64_t commit) {
    babb_mark m = mk(cls, BABB_BEGIN, occ); m.cite = assembly_seq;
    return begin_common(c, m, commit);
}
static int simple(babb_core *c, babb_phase ph, uint32_t inst,
                  uint64_t occ, uint64_t commit, babb_lane lane) {
    babb_mark m = mk(BABB_WORK, ph, occ); size_t from = c->n_marks;
    m.instance = inst;
    if (babb_submit(c, lane, &m)) return -1;
    babb_pump(c, commit);
    return mark_present(c, from, (uint8_t)ph, inst, occ) ? 0 : -1;
}
int babb_punch_end(babb_core *c, uint32_t inst, uint64_t occ, uint64_t commit) {
    return simple(c, BABB_END, inst, occ, commit, LANE_BOUNDARY);
}
int babb_suspend(babb_core *c, uint32_t inst, uint64_t occ, uint64_t commit) {
    return simple(c, BABB_SUSPEND, inst, occ, commit, LANE_BOUNDARY);
}
int babb_resume(babb_core *c, uint32_t inst, uint64_t occ, uint64_t commit) {
    return simple(c, BABB_RESUME, inst, occ, commit, LANE_BOUNDARY);
}
uint32_t babb_lap(babb_core *c, uint32_t inst, babb_class cls,
                  uint64_t occ, uint64_t commit) {
    /* D-35: one composite mark. Stub+mark is the only write pair, so
     * power death yields the whole lap or a typed gap -- never the
     * end alone. cls/sanctioned/provided/assoc describe successor. */
    babb_mark m = mk(cls, BABB_LAP, occ); size_t from = c->n_marks;
    m.instance = inst; m.instance2 = c->next_instance++;
    if (babb_submit(c, LANE_BOUNDARY, &m)) return 0;
    babb_pump(c, commit);
    return mark_present(c, from, BABB_LAP, inst, occ) ? m.instance2 : 0;
}
uint32_t babb_assembly(babb_core *c, babb_class cls, const char *assoc) {
    babb_mark m = mk(cls, BABB_ASSEMBLY, 0);
    m.stratum = BABB_PROJECTED; /* plan, never promotes itself (D-24) */
    if (assoc) strncpy(m.assoc, assoc, sizeof m.assoc - 1);
    size_t from = c->n_marks, i;
    if (babb_submit(c, LANE_ASSEMBLY, &m)) return 0;
    babb_pump(c, 0);
    for (i = from; i < c->n_marks; i++)
        if (c->marks[i].phase == BABB_ASSEMBLY &&
            c->marks[i].stratum == BABB_PROJECTED &&
            strcmp(c->marks[i].assoc, m.assoc) == 0)
            return c->marks[i].seq;
    return 0;
}
int babb_tray_facet(babb_core *c, const char *assoc, uint16_t provided_min) {
    babb_mark m;
    if (!c->tray_seq) return -1; /* tray closed: reflect path (D-29) */
    m = mk(BABB_WORK, BABB_FACET, 0); m.cite = c->tray_seq;
    m.provided_min = provided_min;
    if (assoc) strncpy(m.assoc, assoc, sizeof m.assoc - 1);
    { size_t from = c->n_marks, i;
      if (babb_submit(c, LANE_ASSEMBLY, &m)) return -1;
      babb_pump(c, 0);
      for (i = from; i < c->n_marks; i++)
          if (c->marks[i].phase == BABB_FACET &&
              c->marks[i].cite == m.cite) return 0;
      return -1; }
}
void babb_tray_close(babb_core *c) { c->tray_seq = 0; }
int babb_correct_assoc(babb_core *c, uint32_t cite_seq, const char *assoc,
                       uint64_t occ, uint64_t commit) {
    babb_mark m = mk(BABB_WORK, BABB_FACET, occ);
    m.cite = cite_seq; m.stratum = BABB_REPORTED; /* labelled correction */
    if (assoc) strncpy(m.assoc, assoc, sizeof m.assoc - 1);
    if (babb_submit(c, LANE_ASSEMBLY, &m)) return -1;
    babb_pump(c, commit); return 0;
}
int babb_disposition(babb_core *c, uint32_t inst, uint64_t eff, uint64_t commit) {
    babb_mark m = mk(BABB_WORK, BABB_DISPOSITION, eff);
    m.instance = inst; m.stratum = BABB_REPORTED; /* labelled (D-26) */
    if (babb_submit(c, LANE_DISPOSITION, &m)) return -1;
    babb_pump(c, commit); return 0;
}
uint32_t babb_entry_span(babb_core *c, babb_stratum stratum,
                         babb_class cls, const char *assoc,
                         uint32_t wall_epoch_min, int tz_offset_min,
                         uint16_t duration_min,
                         uint64_t occ, uint64_t commit) {
    babb_mark m = mk(cls, BABB_BEGIN, occ); size_t from = c->n_marks;
    if (stratum == BABB_ENACTED || !duration_min) return 0;
    m.stratum = (uint8_t)stratum;
    m.instance = c->next_instance++;
    m.provided_min = duration_min;
    m.wall_epoch_min = wall_epoch_min;
    m.tz_offset_min = (int16_t)tz_offset_min;
    if (assoc) strncpy(m.assoc, assoc, sizeof m.assoc - 1);
    if (babb_submit(c, stratum == BABB_REPORTED ? LANE_DISPOSITION
                                                : LANE_ASSEMBLY, &m))
        return 0;
    babb_pump(c, commit);
    return mark_present(c, from, BABB_BEGIN, m.instance, occ)
               ? m.instance : 0;
}
int babb_session_mark(babb_core *c, uint16_t act, babb_stratum stratum,
                      uint64_t occ, uint64_t commit) {
    babb_mark m = mk(BABB_WORK, BABB_SESSION, occ);
    m.provided_min = act; m.stratum = (uint8_t)stratum;
    if (babb_submit(c, LANE_DISPOSITION, &m)) return -1;
    babb_pump(c, commit); return 0;
}
int babb_genesis(babb_core *c, uint64_t occ, uint64_t commit) {
    if (c->n_marks) return -1; /* birth once, empty log only */
    return babb_session_mark(c, BABB_SESSION_GENESIS, BABB_ENACTED,
                             occ, commit);
}
int babb_is_today(const babb_core *c, int minute_of_day, int day_offset) {
    (void)c; (void)minute_of_day;
    return day_offset == 0; /* declared boundary shifts offset upstream */
}

/* Fold: replay marks; instance state derived, never stored (issue #3). */
typedef struct { uint32_t id; uint8_t cls, state; /*0 open 1 susp 2 done*/
    uint64_t seg_start, accum; uint16_t provided_min; uint8_t sanctioned;
    uint64_t first_begin, last_end; uint32_t seg_boot; } inst_t;
/* A segment only accrues within the boot that started it: ticks
 * are per-boot monotonic, so a span crossing power death has an
 * unknown length and must never be invented (interrupted time is
 * labelled by absence, not estimated). */
static uint64_t seg_span(const inst_t *t, const babb_mark *m) {
    if (m->boot_id != t->seg_boot || m->tick_occ < t->seg_start) return 0;
    return m->tick_occ - t->seg_start;
}
void babb_fold(const babb_core *c, uint64_t eval, babb_totals *out) {
    inst_t inst[128]; size_t ni = 0, i, j;
    memset(out, 0, sizeof *out); memset(inst, 0, sizeof inst);
    for (i = 0; i < c->n_marks; i++) {
        const babb_mark *m = &c->marks[i]; inst_t *t = NULL;
        if (m->stratum == BABB_PROJECTED) continue; /* plans don't count */
        for (j = 0; j < ni; j++) if (inst[j].id == m->instance) t = &inst[j];
        if (m->phase == BABB_BEGIN && !t && ni < 128) {
            t = &inst[ni++]; t->id = m->instance; t->cls = m->cls;
            t->seg_start = m->tick_occ; t->seg_boot = m->boot_id;
            t->first_begin = m->tick_occ;
            t->provided_min = m->provided_min; t->sanctioned = m->sanctioned;
            if (m->stratum == BABB_REPORTED && m->provided_min) {
                /* Entry span (D-16): claimed duration counts,
                 * labelled reported; never an open instance. */
                t->accum = (uint64_t)m->provided_min * 60000u;
                t->state = 2; t->last_end = m->tick_occ;
            }
        } else if (t && m->phase == BABB_SUSPEND && t->state == 0) {
            t->accum += seg_span(t, m); t->state = 1;
        } else if (t && m->phase == BABB_RESUME &&
                   (t->state == 1 || t->seg_boot != m->boot_id)) {
            /* Resume from suspension, or explicit resume of an
             * instance interrupted by power death: segment
             * re-anchors here, dead span never invented. */
            t->seg_start = m->tick_occ; t->seg_boot = m->boot_id;
            t->state = 0;
        } else if (m->phase == BABB_LAP) {
            /* End instance, begin instance2, same tick (D-35). */
            if (t && t->state != 2) {
                if (t->state == 0) t->accum += seg_span(t, m);
                t->state = 2; t->last_end = m->tick_occ;
            }
            if (m->instance2 && ni < 128) {
                inst_t *u = NULL;
                for (j = 0; j < ni; j++)
                    if (inst[j].id == m->instance2) u = &inst[j];
                if (!u) {
                    u = &inst[ni++]; u->id = m->instance2; u->cls = m->cls;
                    u->seg_start = m->tick_occ; u->seg_boot = m->boot_id;
                    u->first_begin = m->tick_occ;
                    u->provided_min = m->provided_min;
                    u->sanctioned = m->sanctioned;
                }
            }
        } else if (t && (m->phase == BABB_END || m->phase == BABB_DISPOSITION)
                   && t->state != 2) {
            if (t->state == 0) t->accum += seg_span(t, m);
            t->state = 2; t->last_end = m->tick_occ;
        }
    }
    for (j = 0; j < ni; j++) {
        inst_t *t = &inst[j]; uint64_t dur = t->accum, end = t->last_end;
        if (t->state == 0) {
            if (t->seg_boot == c->boot_id && eval >= t->seg_start)
                dur += eval - t->seg_start; /* else interrupted */
            end = eval; out->open_instances++;
        }
        if (t->state == 1) out->suspended_instances++;
        out->by_class_ms[t->cls] += dur; out->run_ms += dur;
        if (t->provided_min) {
            uint64_t prov = (uint64_t)t->provided_min * 60000u;
            if (dur > prov) out->excess_ms += dur - prov;
            else out->unused_ms += prov - dur;
        }
        (void)end;
    }
    out->work_incl_related_ms = out->by_class_ms[BABB_WORK]
                              + out->by_class_ms[BABB_RELATED];
    /* actor/wall/peak: sweep instance envelopes [first_begin,last_end|eval] */
    {
        uint64_t lo = UINT64_MAX, hi = 0;
        for (j = 0; j < ni; j++) {
            uint64_t e = inst[j].state == 2 ? inst[j].last_end : eval;
            if (inst[j].first_begin < lo) lo = inst[j].first_begin;
            if (e > hi) hi = e;
        }
        if (ni) { out->wall_ms = hi - lo; out->actor_ms = out->wall_ms; }
        for (j = 0; j < ni; j++) { unsigned cur = 0; size_t k;
            uint64_t at = inst[j].first_begin;
            for (k = 0; k < ni; k++) {
                uint64_t e = inst[k].state == 2 ? inst[k].last_end : eval;
                if (inst[k].first_begin <= at && at < e) cur++;
            }
            if (cur > out->peak) out->peak = cur;
        }
    }
}
