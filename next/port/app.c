#include "app.h"
#include <string.h>
#include <stdio.h>
static const char *default_codes[]={"01","02","07","12","G","BB","BK","G-07","BB-12"};
void app_init(babb_app *a,babb_core *core){ memset(a,0,sizeof *a);
    a->core=core; a->mode=APP_NORMAL; a->session_open=1;
    grid_init(&a->grid,default_codes,9); }
void app_restore_state(babb_app *a){
    size_t i; uint32_t running_boot=0;
    a->running=0; a->suspended=0; a->running_cls=0;
    for(i=0;i<a->core->n_marks;i++){ const babb_mark *m=&a->core->marks[i];
        if(m->stratum==BABB_PROJECTED) continue;
        switch(m->phase){
        case BABB_BEGIN: a->running=m->instance; a->running_cls=m->cls;
            running_boot=m->boot_id;
            if(a->suspended==m->instance) a->suspended=0;
            break;
        case BABB_LAP: if(a->suspended==m->instance) a->suspended=0;
            a->running=m->instance2; a->running_cls=m->cls;
            running_boot=m->boot_id; break;
        case BABB_SUSPEND: if(a->running==m->instance) a->running=0;
            a->suspended=m->instance; break;
        case BABB_RESUME: a->running=m->instance; running_boot=m->boot_id;
            if(a->suspended==m->instance) a->suspended=0;
            break;
        case BABB_END: case BABB_DISPOSITION:
            if(a->running==m->instance) a->running=0;
            if(a->suspended==m->instance) a->suspended=0;
            break;
        default: break;
        } }
    if(a->running && running_boot!=a->core->boot_id){
        a->suspended=a->running; a->running=0; /* interrupted: held */
    }
}
void app_set_codes(babb_app *a,const char *const *codes,unsigned n){
    grid_init(&a->grid,codes,n); }
static void begin_cls(babb_app *a,babb_class cls,const gesture *g){
    if(a->running && a->running_cls==(int)cls)
        a->running=babb_lap(a->core,a->running,cls,g->tick_occ,g->tick_commit);
    else if(a->running)
        a->running=babb_lap(a->core,a->running,cls,g->tick_occ,g->tick_commit);
    else a->running=babb_punch_begin(a->core,cls,g->tick_occ,g->tick_commit);
    a->running_cls=cls;
}
void app_gesture(babb_app *a,const gesture *g){
    if(a->mode==APP_LOCKED){ if(g->kind==G_BOTH_HOLD) a->mode=APP_NORMAL; return; }
    if(a->mode==APP_GRID){
        grid_gesture(&a->grid,g->kind);
        if(a->grid.result==GRID_CONFIRMED){
            babb_tray_facet(a->core,a->grid.selected,0); /* D-29 tray */
            a->mode=APP_NORMAL;
        } else if(a->grid.result==GRID_CANCELLED) a->mode=APP_NORMAL;
        return;
    }
    if(a->mode==APP_REST_SELECT){
        /* L1 regular REST, R1 BREAK sanctioned (D-27); span via tray facet */
        int sanctioned = (g->kind==G_R1);
        if(g->kind==G_L1||g->kind==G_R1){
            if(a->running) babb_punch_end(a->core,a->running,a->rest_occ,g->tick_commit);
            a->running=babb_rest(a->core,sanctioned,0,a->rest_occ,g->tick_commit);
            a->running_cls=BABB_REST; a->mode=APP_NORMAL;
        } else if(g->kind==G_BOTH1) a->mode=APP_NORMAL; /* cancel */
        return;
    }
    switch(g->kind){
    case G_L1: begin_cls(a,BABB_WORK,g); break;
    case G_L2: begin_cls(a,BABB_LEARN,g); break;
    case G_LHOLD: begin_cls(a,BABB_TEACH,g); break;
    case G_R2: begin_cls(a,BABB_RELATED,g); break;
    case G_R1:
        if(a->suspended && !a->running){
            babb_resume(a->core,a->suspended,g->tick_occ,g->tick_commit);
            a->running=a->suspended; a->suspended=0;
        } else if(a->running){
            babb_suspend(a->core,a->running,g->tick_occ,g->tick_commit);
            a->suspended=a->running; a->running=0;
        } break;
    case G_RHOLD: a->mode=APP_REST_SELECT; a->rest_occ=g->tick_occ; break;
    case G_BOTH1: /* home/grid: open code grid for tray facet */
        { char keep[GRID_MAX_CODES][GRID_CODE_LEN]; unsigned n=a->grid.n_codes,i;
          for(i=0;i<n;i++) memcpy(keep[i],a->grid.codes[i],GRID_CODE_LEN);
          grid_init(&a->grid,0,0); a->grid.n_codes=n;
          for(i=0;i<n;i++) memcpy(a->grid.codes[i],keep[i],GRID_CODE_LEN); }
        a->mode=APP_GRID; break;
    case G_BOTH_HOLD: babb_tray_close(a->core);
        a->session_open=0; a->mode=APP_LOCKED; break;
    default: break;
    }
    if(a->mode==APP_HOME && g->kind!=G_BOTH1) a->mode=APP_NORMAL;
}
int app_usb_anchor(babb_app *a,uint64_t occ,uint64_t commit,int wall_minute){
    babb_mark m; memset(&m,0,sizeof m);
    m.phase=BABB_ANCHOR; m.tick_occ=occ; m.provided_min=(uint16_t)wall_minute;
    if(babb_submit(a->core,LANE_ANCHOR,&m)) return -1;
    babb_pump(a->core,commit); return 0;
}
int app_export_jsonl(const babb_app *a,char *buf,unsigned cap){
    unsigned n=0; size_t i;
    for(i=0;i<a->core->n_marks;i++){ const babb_mark *m=&a->core->marks[i];
        int w=snprintf(buf+n,cap-n,
          "{\"seq\":%u,\"occ\":%llu,\"commit\":%llu,\"boot\":%u,\"inst\":%u,"
          "\"inst2\":%u,\"cite\":%u,\"cls\":%u,\"phase\":%u,\"stratum\":%u,\"sanc\":%u,"
          "\"prov\":%u,\"assoc\":\"%s\"}\n",m->seq,
          (unsigned long long)m->tick_occ,(unsigned long long)m->tick_commit,
          m->boot_id,m->instance,m->instance2,m->cite,m->cls,m->phase,m->stratum,
          m->sanctioned,m->provided_min,m->assoc);
        if(w<0||(unsigned)w>=cap-n) return -1;
        n+=(unsigned)w; }
    return (int)n;
}
