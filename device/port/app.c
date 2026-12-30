#include "app.h"
#include "view.h"
#include <string.h>
#include <stdio.h>
static const char *default_codes[]={"01","02","07","12","G","BB","BK","G-07","BB-12"};
void app_init(babb_app *a,babb_core *core){ memset(a,0,sizeof *a);
    a->core=core; a->mode=APP_NORMAL; a->session_open=1; a->journal_ok=1; a->nav_parent=APP_NORMAL;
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
static void open_menu_at(babb_app*a,unsigned cursor){
    /* Layers (docs/11): TODAY TOTALS CODE NEARBY DAY HELP.
     * A held instance adds a contextual HELD item on top so
     * disposition offers stay one pick away; tray-open presets
     * the cursor on CODE so tag-after-punch stays rapid. */
    static const char*mi[]={"TODAY","TOTALS","CODE","NEARBY","DAY","HELP"};
    static const char*mh[]={"HELD","TODAY","TOTALS","CODE","NEARBY","DAY","HELP"};
    int held=a->suspended&&!a->running;
    ui_list_init(&a->list,held?mh:mi,held?7:6);
    {unsigned i=held?1:0;
     if(held)a->list.icons[0]=IC_WAITING;
     a->list.icons[i]=IC_LAP;a->list.icons[i+1]=IC_TOTALS;
     a->list.icons[i+2]=IC_CODE;a->list.icons[i+3]=IC_NEARBY;
     a->list.icons[i+4]=IC_DAY_CLOSE;a->list.icons[i+5]=IC_SEAL;}
    if(cursor<a->list.n)a->list.cursor=cursor;
    else if(a->core->tray_seq)a->list.cursor=held?3:2; /* CODE */
    a->nav_parent=APP_NORMAL; a->mode=APP_MENU; }
static void open_menu(babb_app*a){open_menu_at(a,99);}
static void open_totals(babb_app*a,unsigned cursor){
    static const char*tw[]={"TODAY","BY CODE","BY TAG","COMBO",
                            "THIS WEEK","THIS MONTH","ALL TIME"};
    int i; ui_list_init(&a->list,tw,7);
    for(i=0;i<7;i++)a->list.icons[i]=IC_TOTALS;
    if(cursor<7)a->list.cursor=cursor;
    a->nav_parent=APP_MENU; a->nav_cursor=(a->suspended&&!a->running)?2:1;
    a->mode=APP_TOTALS; }
static void open_nearby(babb_app*a,unsigned cursor){
    static const char*nb[]={"BB-12 bench","G-07 yard"};
    ui_list_init(&a->list,nb,2);
    a->list.icons[0]=IC_NEARBY;a->list.icons[1]=IC_NEARBY;
    if(cursor<2)a->list.cursor=cursor;
    a->nav_parent=APP_MENU; a->nav_cursor=(a->suspended&&!a->running)?4:3;
    a->mode=APP_NEARBY; }
static void open_day(babb_app*a,unsigned cursor){
    static const char*dy[]={"CLOSE DAY","REOPEN DAY","CLOCK SET"};
    ui_list_init(&a->list,dy,3);
    a->list.icons[0]=IC_DAY_CLOSE;a->list.icons[1]=IC_LOCK;
    a->list.icons[2]=IC_ANCHOR;
    if(cursor<3)a->list.cursor=cursor;
    a->nav_parent=APP_MENU; a->nav_cursor=(a->suspended&&!a->running)?5:4;
    a->mode=APP_DAY; }
static void open_help(babb_app*a,unsigned cursor){
    static const char*hp[]={"LEGEND","GESTURES","CODES READ"};
    ui_list_init(&a->list,hp,3);
    a->list.icons[0]=IC_SEAL;a->list.icons[1]=IC_MENU;
    a->list.icons[2]=IC_CODE;
    if(cursor<3)a->list.cursor=cursor;
    a->nav_parent=APP_MENU; a->nav_cursor=(a->suspended&&!a->running)?6:5;
    a->mode=APP_HELP; }
/* TODAY history: instances recent-first, segment-accurate
 * durations (held never accrues), facet-resolved code. Picking
 * a row corrects its code by superseding facet (D-18). */
static void open_history(babb_app*a,uint64_t eval){
    typedef struct{uint32_t inst,seq;uint64_t seg,accum;int cls,state;
        char assoc[8];} hs;
    static hs h[128]; static char items[UI_LIST_MAX][UI_ITEM_LEN];
    static const char*ptrs[UI_LIST_MAX];
    unsigned nh=0,n=0,j; size_t i;
    memset(h,0,sizeof h);
    for(i=0;i<a->core->n_marks;i++){const babb_mark*m=&a->core->marks[i];hs*t=0;
        if(m->stratum==BABB_PROJECTED)continue;
        for(j=0;j<nh;j++)if(h[j].inst==m->instance)t=&h[j];
        if(m->phase==BABB_BEGIN&&!t&&nh<128){t=&h[nh++];t->inst=m->instance;
            t->seq=m->seq;t->seg=m->tick_occ;t->cls=m->cls;
            snprintf(t->assoc,8,"%s",m->assoc);}
        else if(m->phase==BABB_LAP){
            if(t&&t->state==0)t->accum+=m->tick_occ>t->seg?m->tick_occ-t->seg:0;
            if(t)t->state=2;
            if(nh<128){t=&h[nh++];t->inst=m->instance2;t->seq=m->seq;
                t->seg=m->tick_occ;t->cls=m->cls;
                snprintf(t->assoc,8,"%s",m->assoc);}}
        else if(m->phase==BABB_FACET){
            for(j=0;j<nh;j++)if(h[j].seq==m->cite)
                snprintf(h[j].assoc,8,"%s",m->assoc);}
        else if(t&&m->phase==BABB_SUSPEND&&t->state==0){
            t->accum+=m->tick_occ>t->seg?m->tick_occ-t->seg:0;t->state=1;}
        else if(t&&m->phase==BABB_RESUME&&t->state==1){
            t->seg=m->tick_occ;t->state=0;}
        else if(t&&(m->phase==BABB_END||m->phase==BABB_DISPOSITION)&&t->state!=2){
            if(t->state==0)t->accum+=m->tick_occ>t->seg?m->tick_occ-t->seg:0;
            t->state=2;}}
    for(j=nh;j-- >0&&n<UI_LIST_MAX;){uint64_t d=h[j].accum;char dur[16];
        if(h[j].state==0&&eval>h[j].seg)d+=eval-h[j].seg;
        if(d>=3600000)snprintf(dur,16,"%uh%02u",(unsigned)(d/3600000),
            (unsigned)((d/60000)%60));
        else snprintf(dur,16,"%um",(unsigned)(d/60000));
        snprintf(items[n],UI_ITEM_LEN,"%.4s %.5s %.6s",babb_class_name(h[j].cls),
                 h[j].assoc[0]?h[j].assoc:"--",dur);
        a->hist_cite[n]=h[j].seq; ptrs[n]=items[n]; n++;}
    if(!n){snprintf(items[0],UI_ITEM_LEN,"-- none --");ptrs[0]=items[0];n=1;}
    a->hist_n=n; a->hist_eval=eval; ui_list_init(&a->list,ptrs,n);
    a->nav_parent=APP_MENU; a->nav_cursor=(a->suspended&&!a->running)?1:0;
    a->mode=APP_HISTORY; }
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
    int lap=a->running!=0;
    if(lap) a->running=babb_lap(a->core,a->running,cls,g->tick_occ,g->tick_commit);
    else a->running=babb_punch_begin(a->core,cls,g->tick_occ,g->tick_commit);
    a->running_cls=cls;
    /* Punch depth: lap shows its transient face, then the tray
     * tag countdown; a fresh punch goes straight to tag wait.
     * Neither gates the next punch (D-24/D-29). */
    a->tag_until=g->tick_occ+APP_TAG_MS;
    if(lap){a->lap_until=g->tick_commit+APP_LAP_MS;a->mode=APP_LAP;}
    else a->mode=APP_TAG_WAIT;
}
int app_tick(babb_app *a,uint64_t now){
    if(a->mode==APP_LAP&&now>=a->lap_until){
        a->mode=a->core->tray_seq&&now<a->tag_until?APP_TAG_WAIT:APP_NORMAL;
        return 1;}
    if(a->mode==APP_TAG_WAIT&&now>=a->tag_until){
        babb_tray_close(a->core); a->mode=APP_NORMAL; return 1;}
    return 0; }
/* Back one layer to nav_parent, cursor restored where the
 * parent is a list. NORMAL is the punch layer (home). */
static void go_back(babb_app*a){
    app_mode parent=a->nav_parent; unsigned cur=a->nav_cursor;
    switch(parent){
    case APP_MENU: open_menu_at(a,cur); break;
    case APP_TOTALS: open_totals(a,cur); break;
    case APP_NEARBY: open_nearby(a,cur); break;
    case APP_DAY: open_day(a,cur); break;
    case APP_HELP: open_help(a,cur); break;
    case APP_HISTORY: open_history(a,a->hist_eval);
        if(cur<a->list.n)a->list.cursor=cur;
        break;
    default: a->mode=APP_NORMAL; a->nav_parent=APP_NORMAL; break;
    } }
void app_gesture(babb_app *a,const gesture *g){
    /* Fault face (NO LOG): gestures do not punch invisibly
     * underneath it. Plug in USB; that is the only next act. */
    if(!a->journal_ok) return;
    if(a->mode==APP_START){ if(g->kind==G_BOTH_HOLD){
        /* First use each boot: legend face, both-single back. */
        a->started=1;a->face_view=UI_FACE_LEGEND;
        a->nav_parent=APP_NORMAL;a->mode=APP_FACE;} return; }
    if(a->mode==APP_SLEEP||a->sleeping){ /* wake press consumed, not a punch */
        a->sleeping=0; a->mode=APP_NORMAL; return; }
    if(a->mode==APP_MENU||a->mode==APP_CODE_LIST||a->mode==APP_TOTALS
       ||a->mode==APP_NEARBY||a->mode==APP_DAY||a->mode==APP_HELP
       ||a->mode==APP_HELD_OFFER||a->mode==APP_REST_SPAN
       ||a->mode==APP_HISTORY||a->mode==APP_CORRECT){
        /* List grammar everywhere: R1 next L1 prev R-hold pick,
         * both-single / L-hold back one layer. Punch gestures
         * are inert here, never accidental marks. */
        ui_list_gesture(&a->list,g->kind);
        if(a->list.result==UI_LIST_LEFT){go_back(a);return;}
        if(a->list.result==UI_LIST_PICKED){
            const char*it=a->list.items[a->list.cursor];
            unsigned cur=a->list.cursor;
            if(a->mode==APP_CODE_LIST||a->mode==APP_CORRECT){
                if(!strcmp(it,"new...")){a->list.result=UI_LIST_ACTIVE;/* digit-wheel owed; back still works */}
                else if(a->mode==APP_CORRECT){
                    /* Correction supersedes, never edits (D-18). */
                    babb_correct_assoc(a->core,a->correct_cite,
                        !strcmp(it,"-- none --")?"":it,
                        g->tick_occ,g->tick_commit);
                    if(strcmp(it,"-- none --"))
                        snprintf(a->selected_code,8,"%s",it);
                    a->mode=APP_NORMAL;}
                else if(!strcmp(it,"-- none --")){a->selected_code[0]=0;a->mode=APP_NORMAL;}
                else{snprintf(a->selected_code,8,"%s",it);
                     babb_tray_facet(a->core,it,0); a->mode=APP_NORMAL;}
            } else if(a->mode==APP_MENU){
                if(!strcmp(it,"HELD")){
                    static const char*ho[]={"RESUME","END HELD","KEEP HELD","MENU"};
                    ui_list_init(&a->list,ho,4);
                    a->nav_parent=APP_MENU;a->nav_cursor=0;
                    a->mode=APP_HELD_OFFER;}
                else if(!strcmp(it,"TODAY"))open_history(a,g->tick_occ);
                else if(!strcmp(it,"TOTALS"))open_totals(a,99);
                else if(!strcmp(it,"CODE")){open_code_list(a);
                    a->nav_parent=APP_MENU;
                    a->nav_cursor=(a->suspended&&!a->running)?3:2;}
                else if(!strcmp(it,"NEARBY"))open_nearby(a,99);
                else if(!strcmp(it,"DAY"))open_day(a,99);
                else open_help(a,99); /* HELP */
            } else if(a->mode==APP_TOTALS){
                static const ui_face twf[]={UI_FACE_TOTALS_TODAY,UI_FACE_TOTALS_CODE,
                    UI_FACE_TOTALS_TAG,UI_FACE_TOTALS_COMBO,UI_FACE_MASTER_WEEK,
                    UI_FACE_MASTER_MONTH,UI_FACE_MASTER_ALL};
                a->totals_window=(int)cur;
                a->face_view=twf[cur%7];
                a->nav_parent=APP_TOTALS;a->nav_cursor=cur;
                a->mode=APP_FACE;
            } else if(a->mode==APP_DAY){
                if(!strcmp(it,"CLOSE DAY")){
                    a->nav_parent=APP_DAY;a->nav_cursor=0;
                    a->mode=APP_DAY_CLOSE;}
                else{a->face_view=!strcmp(it,"REOPEN DAY")
                        ?UI_FACE_REOPEN_DAY:UI_FACE_CLOCK_SET;
                    a->nav_parent=APP_DAY;a->nav_cursor=cur;
                    a->mode=APP_FACE;}
            } else if(a->mode==APP_HELP){
                a->face_view=!strcmp(it,"LEGEND")?UI_FACE_LEGEND
                    :!strcmp(it,"GESTURES")?UI_FACE_GESTURES
                    :UI_FACE_CODES_READ;
                a->nav_parent=APP_HELP;a->nav_cursor=cur;
                a->mode=APP_FACE;
            } else if(a->mode==APP_HELD_OFFER){
                if(!strcmp(it,"RESUME")&&a->suspended){
                    babb_resume(a->core,a->suspended,g->tick_occ,g->tick_commit);
                    a->running=a->suspended;a->suspended=0;a->mode=APP_NORMAL;}
                else if(!strcmp(it,"END HELD")&&a->suspended){
                    /* Reported disposition, labelled (D-26). */
                    babb_disposition(a->core,a->suspended,g->tick_occ,g->tick_commit);
                    a->suspended=0;a->mode=APP_NORMAL;}
                else if(!strcmp(it,"MENU"))open_menu(a);
                else a->mode=APP_NORMAL; /* KEEP HELD: none forced */
            } else if(a->mode==APP_REST_SPAN){
                static const uint16_t spans[]={0,10,15,20,30,45,60};
                if(a->running) babb_punch_end(a->core,a->running,a->rest_occ,g->tick_commit);
                a->running=babb_rest(a->core,a->rest_sanctioned,
                    spans[cur%7],a->rest_occ,g->tick_commit);
                a->running_cls=BABB_REST; a->mode=APP_NORMAL;
            } else if(a->mode==APP_HISTORY){
                if(!strcmp(it,"-- none --"))go_back(a);
                else{a->correct_cite=a->hist_cite[cur];
                     open_code_list(a);
                     a->nav_parent=APP_HISTORY;a->nav_cursor=cur;
                     a->mode=APP_CORRECT;}
            } else{ /* NEARBY */
                a->face_view=UI_FACE_NEARBY_ONE;
                a->nav_parent=APP_NEARBY;a->nav_cursor=cur;
                a->mode=APP_FACE;}
        }
        return; }
    if(a->mode==APP_FACE){ if(g->kind==G_LHOLD||g->kind==G_BOTH1)
            go_back(a);
        return; }
    if(a->mode==APP_DAY_CLOSE){
        if(g->kind==G_RHOLD){babb_tray_close(a->core);a->day_closed=1;
            a->session_open=0;a->mode=APP_LOCKED;}
        else if(g->kind==G_LHOLD||g->kind==G_BOTH1)go_back(a);
        return; }
    if(a->mode==APP_LOCKED){ if(g->kind==G_BOTH_HOLD){
        a->day_closed=0;a->session_open=1;a->mode=APP_NORMAL;} return; }
    if(a->mode==APP_REST_SELECT){
        /* L1 regular REST, R1 BREAK sanctioned (D-27), then the
         * provided-span selection; occurrence stays latched at
         * the R-hold edge through both choices. Both-single /
         * L-hold cancels: no mark written. */
        if(g->kind==G_L1||g->kind==G_R1){
            static const char*sp[]={"OPEN","10 MIN","15 MIN","20 MIN",
                                    "30 MIN","45 MIN","60 MIN"};
            a->rest_sanctioned=(g->kind==G_R1);
            ui_list_init(&a->list,sp,7);
            a->list.cursor=a->rest_sanctioned?4:0; /* BREAK defaults 30 */
            a->nav_parent=APP_NORMAL;a->nav_cursor=0;
            a->mode=APP_REST_SPAN;
        } else if(g->kind==G_BOTH1||g->kind==G_LHOLD) a->mode=APP_NORMAL;
        return;
    }
    /* Punch layer (NORMAL/LAP/TAG_WAIT): punch gestures punch,
     * both-single opens MENU always (cursor preset CODE while
     * the tray is open, HELD item on top while held). Lap/tag
     * faces never gate a punch (D-24/D-29). */
    if(a->mode==APP_LAP||a->mode==APP_TAG_WAIT){
        if(g->kind==G_BOTH1){open_menu(a);return;}
        a->mode=APP_NORMAL;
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
    case G_BOTH1: open_menu(a); break;
    case G_BOTH_HOLD: a->nav_parent=APP_NORMAL;a->nav_cursor=0;
        a->mode=APP_DAY_CLOSE; break;
    default: break;
    }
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

const char *app_nav_path(const babb_app*a){
    switch(a->mode){
    case APP_MENU:return "HOME>MENU";
    case APP_HISTORY:return "MENU>TODAY";
    case APP_TOTALS:return "MENU>TOTALS";
    case APP_CODE_LIST:return "MENU>CODE";
    case APP_CORRECT:return "TODAY>FIX";
    case APP_NEARBY:return "MENU>NEARBY";
    case APP_DAY:return "MENU>DAY";
    case APP_HELP:return "MENU>HELP";
    case APP_HELD_OFFER:return "MENU>HELD";
    case APP_DAY_CLOSE:return a->nav_parent==APP_DAY?"DAY>CLOSE":"HOME>CLOSE";
    case APP_FACE:
        switch(a->nav_parent){
        case APP_TOTALS:return "TOTALS>VIEW";
        case APP_NEARBY:return "NEARBY>ONE";
        case APP_DAY:return "DAY>VIEW";
        case APP_HELP:return "HELP>VIEW";
        default:return "HOME>HELP";}
    case APP_REST_SELECT:case APP_REST_SPAN:return "HOME>REST";
    case APP_LOCKED:return "DAY>CLOSED";
    default:return "HOME";}
}
ui_face app_current_face(const babb_app*a,int journal_ok,int log_full){
    if(!journal_ok)return a->core->n_marks?UI_FACE_NO_LOG:UI_FACE_LAUNCH_NO_LOG;
    if(log_full)return UI_FACE_LOG_FULL;
    switch(a->mode){
    case APP_START:return UI_FACE_START_HOLD;
    case APP_SLEEP:return a->running?UI_FACE_SLEEP_RUNNING:UI_FACE_SLEEP_IDLE;
    case APP_MENU:case APP_DAY:case APP_HELP:return UI_FACE_MENU;
    case APP_CODE_LIST:return UI_FACE_PICK_CODE;
    case APP_TOTALS:return UI_FACE_MASTER_PICK;
    case APP_NEARBY:return UI_FACE_NEARBY_LIST;
    case APP_DAY_CLOSE:return UI_FACE_CLOSE_DAY;
    case APP_LOCKED:return UI_FACE_DAY_CLOSED;
    case APP_REST_SELECT:case APP_REST_SPAN:return UI_FACE_REST_OR_BREAK;
    case APP_LAP:return UI_FACE_LAP;
    case APP_TAG_WAIT:return UI_FACE_TAG_WAITING;
    case APP_HELD_OFFER:return UI_FACE_HELD;
    case APP_HISTORY:return UI_FACE_HOME_TODAY;
    case APP_CORRECT:return UI_FACE_PICK_CODE;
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
    ctx->path=app_nav_path(a);
    if(a->mode==APP_TAG_WAIT||a->mode==APP_LAP)
        ctx->tag_wait_left_ms=a->tag_until>now?a->tag_until-now:0;
    if(a->running&&a->running_cls==BABB_REST){size_t i;
        for(i=a->core->n_marks;i-- >0;){const babb_mark*m=&a->core->marks[i];
            if((m->phase==BABB_BEGIN&&m->instance==a->running)
               ||(m->phase==BABB_LAP&&m->instance2==a->running)){
                ctx->rest_elapsed_ms=now>m->tick_occ?now-m->tick_occ:0;
                ctx->rest_set_min=m->provided_min;
                ctx->rest_sanctioned=m->sanctioned;break;}}}
    if(app_wall_estimate(a,now,date_buf,24,time_buf,16,&minute)){
        ctx->anchored=1;ctx->date_str=date_buf;ctx->time_str=time_buf;}
}
