#include "app.h"
#include <string.h>
#include <stdio.h>
static const char *default_codes[]={"01","02","07","12","G","BB","BK","G-07","BB-12"};
void app_init(babb_app *a,babb_core *core){ memset(a,0,sizeof *a);
    a->core=core; a->mode=APP_NORMAL; a->session_open=1;
    grid_init(&a->grid,default_codes,9);
    {unsigned i; a->n_codes=9;
     for(i=0;i<9;i++) snprintf(a->codes[i],8,"%s",default_codes[i]);} }
static void open_code_list(babb_app*a){
    static char items[UI_LIST_MAX][UI_ITEM_LEN]; static const char*ptrs[UI_LIST_MAX];
    static const char*cp[64]; /* static: 1.7K would overflow loop stack */ unsigned i,n;
    for(i=0;i<a->n_codes;i++)cp[i]=a->codes[i];
    n=ui_code_list(a->core,cp,a->n_codes,items,UI_LIST_MAX);
    for(i=0;i<n;i++)ptrs[i]=items[i];
    ui_list_init(&a->list,ptrs,n); a->mode=APP_CODE_LIST; }
static void open_menu(babb_app*a){
    static const char*mi[]={"TOTALS","PICK CODE","NEARBY","CLOSE DAY","HOW CODES READ"};
    ui_list_init(&a->list,mi,5); a->mode=APP_MENU; }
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
    unsigned i; grid_init(&a->grid,codes,n);
    if(n>64)n=64;
    a->n_codes=n;
    for(i=0;i<n;i++) snprintf(a->codes[i],8,"%s",codes[i]); }
static void begin_cls(babb_app *a,babb_class cls,const gesture *g){
    if(a->running && a->running_cls==(int)cls)
        a->running=babb_lap(a->core,a->running,cls,g->tick_occ,g->tick_commit);
    else if(a->running)
        a->running=babb_lap(a->core,a->running,cls,g->tick_occ,g->tick_commit);
    else a->running=babb_punch_begin(a->core,cls,g->tick_occ,g->tick_commit);
    a->running_cls=cls;
}
void app_gesture(babb_app *a,const gesture *g){
    if(a->mode==APP_START){ if(g->kind==G_BOTH_HOLD){a->started=1;a->mode=APP_NORMAL;} return; }
    if(a->mode==APP_SLEEP||a->sleeping){ /* wake press consumed, not a punch */
        a->sleeping=0; a->mode=APP_NORMAL; return; }
    if(a->mode==APP_MENU||a->mode==APP_CODE_LIST||a->mode==APP_TOTALS||a->mode==APP_NEARBY){
        ui_list_gesture(&a->list,g->kind);
        if(a->list.result==UI_LIST_LEFT){a->mode=APP_NORMAL;return;}
        if(a->list.result==UI_LIST_PICKED){
            const char*it=a->list.items[a->list.cursor];
            if(a->mode==APP_CODE_LIST){
                if(!strcmp(it,"-- none --")){a->selected_code[0]=0;a->mode=APP_NORMAL;}
                else if(!strcmp(it,"new...")){a->list.result=UI_LIST_ACTIVE;/* digit-wheel fallback owed */}
                else{snprintf(a->selected_code,8,"%s",it);
                     babb_tray_facet(a->core,it,0); a->mode=APP_NORMAL;}
            } else if(a->mode==APP_MENU){
                if(!strcmp(it,"PICK CODE"))open_code_list(a);
                else if(!strcmp(it,"TOTALS")){static const char*tw[]={"TODAY","THIS WEEK","THIS MONTH","ALL TIME"};
                    ui_list_init(&a->list,tw,4);a->mode=APP_TOTALS;}
                else if(!strcmp(it,"NEARBY")){static const char*nb[]={"BB-12 bench","G-07 yard"};
                    ui_list_init(&a->list,nb,2);a->mode=APP_NEARBY;}
                else if(!strcmp(it,"CLOSE DAY"))a->mode=APP_DAY_CLOSE;
                else{a->face_view=UI_FACE_CODES_READ;a->mode=APP_FACE;}
            } else if(a->mode==APP_TOTALS){
                static const ui_face twf[]={UI_FACE_TOTALS_TODAY,
                    UI_FACE_MASTER_WEEK,UI_FACE_MASTER_MONTH,UI_FACE_MASTER_ALL};
                a->totals_window=(int)a->list.cursor;
                a->face_view=twf[a->list.cursor&3]; a->mode=APP_FACE;
            } else{a->face_view=UI_FACE_NEARBY_ONE;a->mode=APP_FACE;}
        }
        return; }
    if(a->mode==APP_FACE){ if(g->kind==G_LHOLD||g->kind==G_BOTH1)
            a->mode=APP_NORMAL;
        return; }
    if(a->mode==APP_DAY_CLOSE){
        if(g->kind==G_RHOLD){babb_tray_close(a->core);a->day_closed=1;
            a->session_open=0;a->mode=APP_LOCKED;}
        else if(g->kind==G_LHOLD||g->kind==G_BOTH1)a->mode=APP_NORMAL;
        return; }
    if(a->mode==APP_LOCKED){ if(g->kind==G_BOTH_HOLD) a->mode=APP_NORMAL; return; }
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
    case G_BOTH1: /* menu; code list direct while tray open */
        if(a->core->tray_seq) open_code_list(a); else open_menu(a);
        break;
    case G_BOTH_HOLD: a->mode=APP_DAY_CLOSE; break;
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

ui_face app_current_face(const babb_app*a,int journal_ok,int log_full){
    if(!journal_ok)return a->core->n_marks?UI_FACE_NO_LOG:UI_FACE_LAUNCH_NO_LOG;
    if(log_full)return UI_FACE_LOG_FULL;
    switch(a->mode){
    case APP_START:return UI_FACE_START_HOLD;
    case APP_SLEEP:return a->running?UI_FACE_SLEEP_RUNNING:UI_FACE_SLEEP_IDLE;
    case APP_MENU:return UI_FACE_MENU;
    case APP_CODE_LIST:return UI_FACE_PICK_CODE;
    case APP_TOTALS:return UI_FACE_MASTER_PICK;
    case APP_NEARBY:return UI_FACE_NEARBY_LIST;
    case APP_DAY_CLOSE:return UI_FACE_CLOSE_DAY;
    case APP_LOCKED:return UI_FACE_DAY_CLOSED;
    case APP_REST_SELECT:return UI_FACE_REST_OR_BREAK;
    case APP_FACE:return a->face_view;
    default:break;}
    if(a->running&&a->running_cls==BABB_REST)
        return UI_FACE_REST;
    if(a->suspended&&!a->running)return UI_FACE_HELD;
    if(a->running)return UI_FACE_COUNTING;
    return a->wall_epoch_min&&a->anchor_boot==a->core->boot_id
        ?UI_FACE_HOME_TODAY:UI_FACE_HOME_NO_CLOCK;
}
void app_ui_context(const babb_app*a,uint64_t now,int journal_ok,int log_full,
                    ui_context*ctx,char*date_buf,char*time_buf){
    int minute=-1; memset(ctx,0,sizeof *ctx);
    ctx->journal_ok=journal_ok;ctx->log_full=log_full;ctx->eval_tick=now;
    ctx->selected_cls=a->running?a->running_cls:-1;
    ctx->selected_code=a->selected_code[0]?a->selected_code:0;
    ctx->punch_no=(unsigned)a->core->n_marks;
    ctx->day_closed=a->day_closed;ctx->sleeping=a->sleeping;
    ctx->totals_window=a->totals_window;
    if(app_wall_estimate(a,now,date_buf,24,time_buf,16,&minute)){
        ctx->anchored=1;ctx->date_str=date_buf;ctx->time_str=time_buf;}
}
