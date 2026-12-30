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
        case BABB_ANCHOR:
            if(m->wall_epoch_min){ a->wall_epoch_min=m->wall_epoch_min;
                a->tz_offset_min=m->tz_offset_min;
                a->anchor_tick=m->tick_occ; a->anchor_boot=m->boot_id; }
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
uint32_t app_usb_anchor(babb_app *a,uint64_t occ,uint64_t commit,
                        uint32_t wall_epoch_min,int tz_offset_min){
    babb_mark m; long local; memset(&m,0,sizeof m);
    m.phase=BABB_ANCHOR; m.tick_occ=occ;
    m.wall_epoch_min=wall_epoch_min;
    m.tz_offset_min=(int16_t)tz_offset_min;
    local=(long)wall_epoch_min+tz_offset_min;
    m.provided_min=(uint16_t)(((local%1440)+1440)%1440);
    if(babb_submit(a->core,LANE_ANCHOR,&m)) return 0;
    if(!babb_pump(a->core,commit)) return 0;
    { const babb_mark *last=&a->core->marks[a->core->n_marks-1];
      if(last->phase!=BABB_ANCHOR) return 0;
      a->wall_epoch_min=wall_epoch_min;
      a->tz_offset_min=(int16_t)tz_offset_min;
      a->anchor_tick=occ; a->anchor_boot=a->core->boot_id;
      return last->seq; }
}
/* Civil date from days since 1970-01-01 (Howard Hinnant algorithm). */
static void civil(long days,int*y,unsigned*mo,unsigned*d){
    long z=days+719468, era=(z>=0?z:z-146096)/146097;
    unsigned doe=(unsigned)(z-era*146097);
    unsigned yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
    long yy=(long)yoe+era*400;
    unsigned doy=doe-(365*yoe+yoe/4-yoe/100);
    unsigned mp=(5*doy+2)/153;
    *d=doy-(153*mp+2)/5+1; *mo=mp<10?mp+3:mp-9; *y=(int)(yy+(*mo<=2));
}
int app_wall_estimate(const babb_app *a,uint64_t now_tick,
                      char *date,unsigned date_cap,
                      char *time,unsigned time_cap,int *minute_of_day){
    long local_min; unsigned sec; int y; unsigned mo,d;
    if(!a->wall_epoch_min||a->anchor_boot!=a->core->boot_id) return 0;
    if(now_tick<a->anchor_tick) return 0;
    local_min=(long)a->wall_epoch_min+a->tz_offset_min
             +(long)((now_tick-a->anchor_tick)/60000);
    sec=(unsigned)(((now_tick-a->anchor_tick)/1000)%60);
    civil(local_min/1440,&y,&mo,&d);
    if(date) snprintf(date,date_cap,"%04d-%02u-%02u",y,mo,d);
    if(time) snprintf(time,time_cap,"%02ld:%02ld:%02u",
                      (local_min%1440)/60,local_min%60,sec);
    if(minute_of_day) *minute_of_day=(int)(local_min%1440);
    return 1;
}
int app_export_jsonl(const babb_app *a,char *buf,unsigned cap){
    unsigned n=0; size_t i;
    for(i=0;i<a->core->n_marks;i++){ const babb_mark *m=&a->core->marks[i];
        int w=snprintf(buf+n,cap-n,
          "{\"seq\":%u,\"occ\":%llu,\"commit\":%llu,\"boot\":%u,\"inst\":%u,"
          "\"inst2\":%u,\"cite\":%u,\"cls\":%u,\"phase\":%u,\"stratum\":%u,\"sanc\":%u,"
          "\"prov\":%u,\"assoc\":\"%s\",\"wall\":%u,\"tz\":%d,\"chain\":0}\n",m->seq,
          (unsigned long long)m->tick_occ,(unsigned long long)m->tick_commit,
          m->boot_id,m->instance,m->instance2,m->cite,m->cls,m->phase,m->stratum,
          m->sanctioned,m->provided_min,m->assoc,m->wall_epoch_min,(int)m->tz_offset_min);
        if(w<0||(unsigned)w>=cap-n) return -1;
        n+=(unsigned)w; }
    return (int)n;
}
