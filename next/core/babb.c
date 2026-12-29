#include "babb.h"
#include <string.h>

void babb_init(babb_core *c, uint32_t boot_id, babb_storage storage) {
    memset(c, 0, sizeof *c);
    c->boot_id = boot_id; c->storage = storage;
    c->next_seq = 1; c->next_instance = 1;
    c->day_boundary_min = 0;
}

int babb_submit(babb_core *c, babb_lane lane, const babb_mark *m) {
    size_t i;
    if (c->n_marks >= BABB_MAX_MARKS) { c->refusals++; return -1; }
    for (i = 0; i < BABB_QUEUE_PER_LANE; i++)
        if (!c->queue[lane][i].used) {
            c->queue[lane][i].mark = *m;
            c->queue[lane][i].lane = (uint8_t)lane;
            c->queue[lane][i].used = 1;
            return 0;
        }
    c->refusals++; return -1; /* loud refusal, never silent drop (D-32) */
}

static int write_one(babb_core *c, babb_mark *m, uint64_t commit) {
    m->seq = c->next_seq; m->tick_commit = commit; m->boot_id = c->boot_id;
    if (c->storage.write_stub &&
        c->storage.write_stub(c->storage.ctx, m->seq, m->tick_occ, m->boot_id))
        return -1;
    if (c->storage.write_mark && c->storage.write_mark(c->storage.ctx, m))
        return -1; /* stub stands: recovers as typed gap (D-32) */
    c->marks[c->n_marks++] = *m; c->next_seq++;
    return 0;
}

size_t babb_pump(babb_core *c, uint64_t commit) {
    size_t written = 0; int lane; size_t i;
    for (lane = 0; lane < LANE_COUNT; lane++)
        for (i = 0; i < BABB_QUEUE_PER_LANE; i++)
            if (c->queue[lane][i].used) {
                babb_mark m = c->queue[lane][i].mark;
                c->queue[lane][i].used = 0;
                if (write_one(c, &m, commit) == 0) {
                    written++;
                    if (lane == LANE_BOUNDARY) c->tray_seq = m.seq;
                }
            }
    return written;
}

static babb_mark mk(babb_class cls, babb_phase ph, uint64_t occ) {
    babb_mark m; memset(&m, 0, sizeof m);
    m.cls = (uint8_t)cls; m.phase = (uint8_t)ph;
    m.stratum = BABB_ENACTED; m.tick_occ = occ; return m;
}
static uint32_t begin_common(babb_core *c, babb_mark m, uint64_t commit) {
    m.instance = c->next_instance++;
    if (babb_submit(c, LANE_BOUNDARY, &m)) return 0;
    babb_pump(c, commit);
    return m.instance;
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
    babb_mark m = mk(BABB_WORK, ph, occ); m.instance = inst;
    if (babb_submit(c, lane, &m)) return -1;
    babb_pump(c, commit); return 0;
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
    /* Atomic pair: both queued before pump, same occurrence tick. */
    babb_mark end = mk(BABB_WORK, BABB_END, occ); end.instance = inst;
    babb_mark beg = mk(cls, BABB_BEGIN, occ); beg.instance = c->next_instance++;
    if (babb_submit(c, LANE_BOUNDARY, &end)) return 0;
    if (babb_submit(c, LANE_BOUNDARY, &beg)) return 0;
    babb_pump(c, commit);
    return beg.instance;
}
uint32_t babb_assembly(babb_core *c, babb_class cls, const char *assoc) {
    babb_mark m = mk(cls, BABB_ASSEMBLY, 0);
    m.stratum = BABB_PROJECTED; /* plan, never promotes itself (D-24) */
    if (assoc) strncpy(m.assoc, assoc, sizeof m.assoc - 1);
    if (babb_submit(c, LANE_ASSEMBLY, &m)) return 0;
    babb_pump(c, 0);
    return c->marks[c->n_marks - 1].seq;
}
int babb_tray_facet(babb_core *c, const char *assoc, uint16_t provided_min) {
    babb_mark m;
    if (!c->tray_seq) return -1; /* tray closed: reflect path (D-29) */
    m = mk(BABB_WORK, BABB_FACET, 0); m.cite = c->tray_seq;
    m.provided_min = provided_min;
    if (assoc) strncpy(m.assoc, assoc, sizeof m.assoc - 1);
    if (babb_submit(c, LANE_ASSEMBLY, &m)) return -1;
    babb_pump(c, 0); return 0;
}
void babb_tray_close(babb_core *c) { c->tray_seq = 0; }
int babb_disposition(babb_core *c, uint32_t inst, uint64_t eff, uint64_t commit) {
    babb_mark m = mk(BABB_WORK, BABB_DISPOSITION, eff);
    m.instance = inst; m.stratum = BABB_REPORTED; /* labelled (D-26) */
    if (babb_submit(c, LANE_DISPOSITION, &m)) return -1;
    babb_pump(c, commit); return 0;
}
int babb_is_today(const babb_core *c, int minute_of_day, int day_offset) {
    (void)c; (void)minute_of_day;
    return day_offset == 0; /* declared boundary shifts offset upstream */
}

/* Fold: replay marks; instance state derived, never stored (issue #3). */
typedef struct { uint32_t id; uint8_t cls, state; /*0 open 1 susp 2 done*/
    uint64_t seg_start, accum; uint16_t provided_min; uint8_t sanctioned;
    uint64_t first_begin, last_end; } inst_t;
void babb_fold(const babb_core *c, uint64_t eval, babb_totals *out) {
    inst_t inst[128]; size_t ni = 0, i, j;
    memset(out, 0, sizeof *out); memset(inst, 0, sizeof inst);
    for (i = 0; i < c->n_marks; i++) {
        const babb_mark *m = &c->marks[i]; inst_t *t = NULL;
        if (m->stratum == BABB_PROJECTED) continue; /* plans don't count */
        for (j = 0; j < ni; j++) if (inst[j].id == m->instance) t = &inst[j];
        if (m->phase == BABB_BEGIN && !t && ni < 128) {
            t = &inst[ni++]; t->id = m->instance; t->cls = m->cls;
            t->seg_start = m->tick_occ; t->first_begin = m->tick_occ;
            t->provided_min = m->provided_min; t->sanctioned = m->sanctioned;
        } else if (t && m->phase == BABB_SUSPEND && t->state == 0) {
            t->accum += m->tick_occ - t->seg_start; t->state = 1;
        } else if (t && m->phase == BABB_RESUME && t->state == 1) {
            t->seg_start = m->tick_occ; t->state = 0;
        } else if (t && (m->phase == BABB_END || m->phase == BABB_DISPOSITION)
                   && t->state != 2) {
            if (t->state == 0) t->accum += m->tick_occ - t->seg_start;
            t->state = 2; t->last_end = m->tick_occ;
        }
    }
    for (j = 0; j < ni; j++) {
        inst_t *t = &inst[j]; uint64_t dur = t->accum, end = t->last_end;
        if (t->state == 0) { dur += eval - t->seg_start; end = eval; out->open_instances++; }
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
