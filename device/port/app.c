#include "app.h"
#include "view.h"
#include <string.h>
#include <stdio.h>
static const char *default_codes[]={"01","02","07","12","G","BB","BK","G-07","BB-12"};
void app_init(babb_app *a,babb_core *core){ memset(a,0,sizeof *a);
    a->core=core; a->mode=APP_NORMAL; a->session_open=1; a->journal_ok=1; a->nav_parent=APP_NORMAL;
    grid_init(&a->grid,default_codes,9);
    {unsigned i; a->n_codes=9;
     for(i=0;i<9;i++) snprintf(a->codes[i],8,"%s",default_codes[i]);}
    bonjour_init(&a->bj,"BB-12","bench",
                 BONJOUR_OFFER_CLOCK|BONJOUR_OFFER_HELLO); }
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
    static const char*mi[]={"TODAY","TOTALS","CODE","ADD REPORTED",
                            "ADD PLANNED","NEARBY","DAY","HELP"};
    static const char*mh[]={"HELD","TODAY","TOTALS","CODE","ADD REPORTED",
                            "ADD PLANNED","NEARBY","DAY","HELP"};
    int held=a->suspended&&!a->running;
    ui_list_init(&a->list,held?mh:mi,held?9:8);
    {unsigned i=held?1:0;
     if(held)a->list.icons[0]=IC_WAITING;
     a->list.icons[i]=IC_LAP;a->list.icons[i+1]=IC_TOTALS;
     a->list.icons[i+2]=IC_CODE;a->list.icons[i+3]=IC_REPORTED;
     a->list.icons[i+4]=IC_PLANNED;a->list.icons[i+5]=IC_NEARBY;
     a->list.icons[i+6]=IC_DAY_CLOSE;a->list.icons[i+7]=IC_SEAL;}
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
    static char items[BONJOUR_MAX_PEERS][UI_ITEM_LEN];
    static const char*ptrs[BONJOUR_MAX_PEERS]; unsigned n=0; int i;
    bonjour_look(&a->bj); /* listening shares nothing */
    for(i=0;i<BONJOUR_MAX_PEERS;i++)if(a->bj.peers[i].used){
        snprintf(items[n],UI_ITEM_LEN,"%.7s %.8s",a->bj.peers[i].code,
                 a->bj.peers[i].place);
        ptrs[n]=items[n]; n++; }
    if(!n){snprintf(items[0],UI_ITEM_LEN,"none heard");
        ptrs[0]=items[0]; n=1;}
    ui_list_init(&a->list,ptrs,n);
    for(i=0;i<(int)n;i++)a->list.icons[i]=IC_NEARBY;
    if(cursor<n)a->list.cursor=cursor;
    a->nav_parent=APP_MENU; a->nav_cursor=(a->suspended&&!a->running)?6:5;
    a->mode=APP_NEARBY; }
static void open_day(babb_app*a,unsigned cursor){
    static const char*dy[]={"CLOSE DAY","REOPEN DAY","CLOCK SET",
                            "EXPORT","ARCHIVE"};
    ui_list_init(&a->list,dy,5);
    a->list.icons[0]=IC_DAY_CLOSE;a->list.icons[1]=IC_LOCK;
    a->list.icons[2]=IC_ANCHOR;a->list.icons[3]=IC_EXPORT;
    a->list.icons[4]=IC_ARCHIVE;
    if(cursor<5)a->list.cursor=cursor;
    a->nav_parent=APP_MENU; a->nav_cursor=(a->suspended&&!a->running)?7:6;
    a->mode=APP_DAY; }
static void open_help(babb_app*a,unsigned cursor){
    static const char*hp[]={"LEGEND","GESTURES","CODES READ"};
    ui_list_init(&a->list,hp,3);
    a->list.icons[0]=IC_SEAL;a->list.icons[1]=IC_MENU;
    a->list.icons[2]=IC_CODE;
    if(cursor<3)a->list.cursor=cursor;
    a->nav_parent=APP_MENU; a->nav_cursor=(a->suspended&&!a->running)?8:7;
    a->mode=APP_HELP; }

/* Entry depth (D-16/D-28): ADD REPORTED makes up a missed punch
 * (hollow token, counts, labelled); ADD PLANNED is a future span
 * (dashed token, never counts, never runs). Wheels are lists:
 * kind -> code -> day -> hour -> minute -> length -> save.
 * Claimed wall start needs the anchor; without a clock the flow
 * still walks but SAVE refuses (CLOCK NOT SET, nothing invented).
 * Reported start must not be future; planned must be future. */
static const uint16_t add_lens[]={15,30,45,60,90,120,180,240,360,480};
static void open_add_kind(babb_app*a){
    static const char*kn[]={"WORK","LEARN","TEACH","RELATED","PAUSE","REST"};
    ui_list_init(&a->list,kn,6);
    a->list.cursor=(unsigned)a->add_cls;
    a->nav_parent=APP_MENU;
    a->nav_cursor=(a->suspended&&!a->running)?(a->add_reported?4:5)
                                             :(a->add_reported?3:4);
    a->mode=APP_ADD_KIND; }
static void open_add_code(babb_app*a){
    open_code_list(a); a->mode=APP_ADD_CODE;
    a->nav_parent=APP_ADD_KIND; a->nav_cursor=(unsigned)a->add_cls; }
static void open_add_day(babb_app*a){
    static const char*dr[]={"TODAY","YESTERDAY","2 DAYS AGO","3 DAYS AGO",
                            "4 DAYS AGO","5 DAYS AGO","6 DAYS AGO","7 DAYS AGO"};
    static const char*dp[]={"TODAY","TOMORROW","IN 2 DAYS","IN 3 DAYS",
                            "IN 4 DAYS","IN 5 DAYS","IN 6 DAYS","IN 7 DAYS"};
    ui_list_init(&a->list,a->add_reported?dr:dp,8);
    a->list.cursor=(unsigned)(a->add_day_off<0?-a->add_day_off:a->add_day_off);
    a->nav_parent=APP_ADD_CODE; a->nav_cursor=0; a->mode=APP_ADD_DAY; }
static void open_add_hour(babb_app*a){
    static char items[24][UI_ITEM_LEN]; static const char*ptrs[24]; int i;
    for(i=0;i<24;i++){snprintf(items[i],UI_ITEM_LEN,"%02d:00",i);ptrs[i]=items[i];}
    ui_list_init(&a->list,ptrs,24);
    a->list.cursor=(unsigned)a->add_hour;
    a->nav_parent=APP_ADD_DAY;
    a->nav_cursor=(unsigned)(a->add_day_off<0?-a->add_day_off:a->add_day_off);
    a->mode=APP_ADD_HOUR; }
static void open_add_min(babb_app*a){
    static const char*mn[]={"00","05","10","15","20","25",
                            "30","35","40","45","50","55"};
    ui_list_init(&a->list,mn,12);
    a->list.cursor=(unsigned)(a->add_min/5);
    a->nav_parent=APP_ADD_HOUR; a->nav_cursor=(unsigned)a->add_hour;
    a->mode=APP_ADD_MIN; }
static void open_add_len(babb_app*a){
    static char items[10][UI_ITEM_LEN]; static const char*ptrs[10]; int i;
    for(i=0;i<10;i++){snprintf(items[i],UI_ITEM_LEN,"%u MIN",add_lens[i]);
        ptrs[i]=items[i]; if(add_lens[i]==a->add_dur_min)a->list.cursor=(unsigned)i;}
    ui_list_init(&a->list,ptrs,10);
    for(i=0;i<10;i++)if(add_lens[i]==a->add_dur_min)a->list.cursor=(unsigned)i;
    a->nav_parent=APP_ADD_MIN; a->nav_cursor=(unsigned)(a->add_min/5);
    a->mode=APP_ADD_LEN; }
/* Claimed local start vs anchored now, in local epoch minutes.
 * Returns 1 and fills *wall_utc when anchored this boot. */
static int add_claimed(const babb_app*a,uint64_t now,uint32_t*wall_utc,
                       long*delta_min){
    long local_now, local_start;
    if(!a->wall_epoch_min||a->anchor_boot!=a->core->boot_id)return 0;
    local_now=(long)a->wall_epoch_min+a->tz_offset_min
             +(long)((now-a->anchor_tick)/60000);
    local_start=(local_now/1440)*1440+(long)a->add_day_off*1440
               +a->add_hour*60+a->add_min;
    if(delta_min)*delta_min=local_start-local_now;
    if(wall_utc)*wall_utc=(uint32_t)(local_start-a->tz_offset_min);
    return 1; }
static void open_add_confirm(babb_app*a,uint64_t now){
    long delta=0; int anchored=add_claimed(a,now,0,&delta);
    const char*day=a->add_day_off==0?"TODAY":
        a->add_day_off==-1?"YESTERDAY":a->add_day_off==1?"TOMORROW":
        a->add_day_off<0?"DAYS AGO":"DAYS ON";
    snprintf(a->add_when,20,"%s %02d:%02d",day,a->add_hour,a->add_min);
    snprintf(a->add_len,12,"%u MIN",a->add_dur_min);
    snprintf(a->add_note,20,"%s",!anchored?"CLOCK NOT SET":
        a->add_reported&&delta>0?"IN FUTURE":
        !a->add_reported&&delta<=0?"IN PAST":"");
    a->nav_parent=APP_ADD_LEN; a->nav_cursor=0; a->mode=APP_ADD_CONFIRM; }
static void start_add(babb_app*a,int reported,uint64_t now){
    int minute=-1; char db[24],tb[16];
    a->add_reported=reported; a->add_cls=BABB_WORK;
    snprintf(a->add_code,8,"%s",a->selected_code);
    a->add_dur_min=60;
    if(app_wall_estimate(a,now,db,24,tb,16,&minute)&&minute>=0){
        /* Reported defaults to an hour ago (missed punch);
         * planned to the next hour. Wheels adjust from there. */
        int start=minute+(reported?-60:60);
        a->add_day_off=start<0?-1:start>=1440?1:0;
        start=((start%1440)+1440)%1440;
        a->add_hour=start/60; a->add_min=(start%60)/5*5;
    } else { a->add_day_off=reported?0:1; a->add_hour=9; a->add_min=0; }
    open_add_kind(a); }
/* TODAY history: instances recent-first, segment-accurate
 * durations (held never accrues), facet-resolved code. Picking
 * a row corrects its code by superseding facet (D-18). */
static void open_history(babb_app*a,uint64_t eval){
    typedef struct{uint32_t inst,seq;uint64_t seg,accum;int cls,state,stratum;
        char assoc[8];} hs;
    static hs h[128]; static char items[UI_LIST_MAX][UI_ITEM_LEN];
    static const char*ptrs[UI_LIST_MAX];
    unsigned nh=0,n=0,j; size_t i;
    memset(h,0,sizeof h);
    for(i=0;i<a->core->n_marks;i++){const babb_mark*m=&a->core->marks[i];hs*t=0;
        for(j=0;j<nh;j++)if(h[j].inst==m->instance)t=&h[j];
        if(m->phase==BABB_BEGIN&&!t&&nh<128){t=&h[nh++];t->inst=m->instance;
            t->seq=m->seq;t->seg=m->tick_occ;t->cls=m->cls;
            t->stratum=m->stratum;
            snprintf(t->assoc,8,"%s",m->assoc);
            if(m->stratum!=BABB_ENACTED&&m->provided_min){
                t->accum=(uint64_t)m->provided_min*60000;t->state=2;}}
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
    {unsigned k;for(k=0;k<n;k++){/* token icon by stratum of cited mark */
        size_t q; a->list.icons[k]=IC_SEAL;
        for(q=0;q<a->core->n_marks;q++)if(a->core->marks[q].seq==a->hist_cite[k]){
            a->list.icons[k]=a->core->marks[q].stratum==BABB_REPORTED?IC_REPORTED:
                a->core->marks[q].stratum==BABB_PROJECTED?IC_PLANNED:IC_SEAL;
            break;}}}
    a->nav_parent=APP_MENU; a->nav_cursor=(a->suspended&&!a->running)?1:0;
    a->mode=APP_HISTORY; }
void app_restore_state(babb_app *a){
    size_t i; uint32_t running_boot=0;
    a->running=0; a->suspended=0; a->running_cls=0;
    for(i=0;i<a->core->n_marks;i++){ const babb_mark *m=&a->core->marks[i];
        if(m->stratum!=BABB_ENACTED&&m->phase!=BABB_ANCHOR&&m->phase!=BABB_SESSION) continue;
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
        case BABB_SESSION:
            a->day_closed=(m->provided_min==BABB_SESSION_CLOSE);
            a->session_open=!a->day_closed;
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
    if(bonjour_tick(&a->bj,now)&&a->mode==APP_NEARBY)
        open_nearby(a,a->list.cursor);
    if(a->bj.state==BJ_ASKED&&a->mode!=APP_FACE){
        a->face_view=UI_FACE_NEARBY_ASKED;
        a->nav_parent=APP_MENU;a->nav_cursor=5;a->mode=APP_FACE;
        return 1;}
    if(a->bj.state==BJ_GRANTED&&a->mode==APP_FACE&&
       a->face_view==UI_FACE_NEARBY_WAITING){
        a->face_view=UI_FACE_NEARBY_GRANTED; return 1;}
    if(a->mode==APP_WAKE&&now>=a->wake_until){
        a->mode=APP_NORMAL; return 1;}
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
    case APP_ADD_KIND: open_add_kind(a); break;
    case APP_ADD_CODE: open_add_code(a); break;
    case APP_ADD_DAY: open_add_day(a); break;
    case APP_ADD_HOUR: open_add_hour(a); break;
    case APP_ADD_MIN: open_add_min(a); break;
    case APP_ADD_LEN: open_add_len(a); break;
    case APP_HISTORY: open_history(a,a->hist_eval);
        if(cur<a->list.n)a->list.cursor=cur;
        break;
    default: a->mode=APP_NORMAL; a->nav_parent=APP_NORMAL; break;
    } }

void app_boot(babb_app*a,int archived,int updated){
    a->archived=archived;
    if(!a->journal_ok){a->boot_face=UI_FACE_LAUNCH_NO_LOG;return;}
    if(!a->core->n_marks){a->boot_face=UI_FACE_GENESIS;return;}
    if(updated){a->boot_face=UI_FACE_UPDATED;return;}
    if(archived){a->boot_face=UI_FACE_ARCHIVED;return;}
    if(a->suspended&&!a->running){a->boot_face=UI_FACE_POWER_BACK;return;}
    a->boot_face=UI_FACE_LEGEND; }
void app_export_done(babb_app*a){
    a->export_done=1; a->face_view=UI_FACE_ARCHIVED;
    a->nav_parent=APP_DAY; a->nav_cursor=3; a->mode=APP_FACE; }
/* Digit/letter wheel: R1/L1 spin, R-hold add char, L-hold
 * delete (or back when empty), both-single done (or back). */
static const char wheel_chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
#define WHEEL_N 37
static void open_wheel(babb_app*a,app_mode ret){
    a->wheel_return=ret; a->wheel_code[0]=0; a->wheel_pos=0;
    a->wheel_idx=0; a->mode=APP_NEW_CODE; }
static void wheel_done(babb_app*a,const gesture*g){
    const char*code=a->wheel_code; unsigned i; int seen=0;
    for(i=0;i<a->n_codes;i++)if(!strcmp(a->codes[i],code))seen=1;
    if(!seen&&a->n_codes<64)
        snprintf(a->codes[a->n_codes++],8,"%s",code);
    if(a->wheel_return==APP_ADD_CODE){
        snprintf(a->add_code,8,"%s",code); open_add_day(a); }
    else if(a->wheel_return==APP_CORRECT){
        babb_correct_assoc(a->core,a->correct_cite,code,
                           g->tick_occ,g->tick_commit);
        snprintf(a->selected_code,8,"%s",code); a->mode=APP_NORMAL; }
    else{ snprintf(a->selected_code,8,"%s",code);
          babb_tray_facet(a->core,code,0); a->mode=APP_NORMAL; } }
void app_gesture(babb_app *a,const gesture *g){
    /* Fault face (NO LOG): gestures do not punch invisibly
     * underneath it. Plug in USB; that is the only next act. */
    if(!a->journal_ok) return;
    if(a->mode==APP_START){ if(g->kind==G_BOTH_HOLD){
        a->started=1;
        if(a->boot_face==UI_FACE_GENESIS){a->mode=APP_GENESIS;}
        else{a->face_view=a->boot_face?a->boot_face:UI_FACE_LEGEND;
             a->nav_parent=APP_NORMAL;a->mode=APP_FACE;}} return; }
    if(a->mode==APP_GENESIS){
        /* Human confirmation: both-hold births the log once. */
        if(g->kind==G_BOTH_HOLD&&
           babb_genesis(a->core,g->tick_occ,g->tick_commit)==0){
            a->face_view=UI_FACE_LOG_MADE;
            a->nav_parent=APP_NORMAL;a->mode=APP_FACE;}
        return; }
    if(a->mode==APP_NEW_CODE){
        if(g->kind==G_R1)a->wheel_idx=(a->wheel_idx+1)%WHEEL_N;
        else if(g->kind==G_L1)
            a->wheel_idx=(a->wheel_idx+WHEEL_N-1)%WHEEL_N;
        else if(g->kind==G_RHOLD){
            if(a->wheel_pos<7){
                a->wheel_code[a->wheel_pos++]=wheel_chars[a->wheel_idx];
                a->wheel_code[a->wheel_pos]=0;
                /* letter then digits: spin to 0 after first char */
                if(a->wheel_pos==1)a->wheel_idx=26; } }
        else if(g->kind==G_LHOLD){
            if(a->wheel_pos)a->wheel_code[--a->wheel_pos]=0;
            else{a->mode=a->wheel_return;
                 if(a->mode==APP_ADD_CODE)open_add_code(a);
                 else open_code_list(a),
                      a->mode=a->wheel_return;} }
        else if(g->kind==G_BOTH1){
            if(a->wheel_pos)wheel_done(a,g);
            else{a->mode=a->wheel_return;
                 if(a->mode==APP_ADD_CODE)open_add_code(a);
                 else open_code_list(a),a->mode=a->wheel_return;} }
        return; }
    if(a->mode==APP_EXPORT){
        if(g->kind==G_RHOLD&&a->export_done&&!a->archived){
            /* Archive checkpoint mark; partition truncate stays
             * an explicit serial act after verified export. */
            babb_session_mark(a->core,BABB_SESSION_ARCHIVE,
                              BABB_ENACTED,g->tick_occ,g->tick_commit);
            a->archived=1;a->face_view=UI_FACE_ARCHIVED;
            a->nav_parent=APP_DAY;a->nav_cursor=4;a->mode=APP_FACE;}
        else if(g->kind==G_LHOLD||g->kind==G_BOTH1)go_back(a);
        return; }
    if(a->mode==APP_SLEEP||a->sleeping){ /* wake press consumed, not a punch */
        a->sleeping=0; a->mode=APP_WAKE;
        a->wake_until=g->tick_commit+1500; return; }
    if(a->mode==APP_WAKE){ if(g->kind==G_BOTH1){open_menu(a);return;}
        a->mode=APP_NORMAL; /* fall through: punch never gated */ }
    if(a->mode==APP_MENU||a->mode==APP_CODE_LIST||a->mode==APP_TOTALS
       ||a->mode==APP_NEARBY||a->mode==APP_DAY||a->mode==APP_HELP
       ||a->mode==APP_HELD_OFFER||a->mode==APP_REST_SPAN
       ||a->mode==APP_HISTORY||a->mode==APP_CORRECT
       ||a->mode==APP_ADD_KIND||a->mode==APP_ADD_CODE
       ||a->mode==APP_ADD_DAY||a->mode==APP_ADD_HOUR
       ||a->mode==APP_ADD_MIN||a->mode==APP_ADD_LEN){
        /* List grammar everywhere: R1 next L1 prev R-hold pick,
         * both-single / L-hold back one layer. Punch gestures
         * are inert here, never accidental marks. */
        ui_list_gesture(&a->list,g->kind);
        if(a->list.result==UI_LIST_LEFT){go_back(a);return;}
        if(a->list.result==UI_LIST_PICKED){
            const char*it=a->list.items[a->list.cursor];
            unsigned cur=a->list.cursor;
            if(a->mode==APP_ADD_KIND){a->add_cls=(int)cur;open_add_code(a);}
            else if(a->mode==APP_ADD_DAY){
                a->add_day_off=a->add_reported?-(int)cur:(int)cur;
                open_add_hour(a);}
            else if(a->mode==APP_ADD_HOUR){a->add_hour=(int)cur;open_add_min(a);}
            else if(a->mode==APP_ADD_MIN){a->add_min=(int)cur*5;open_add_len(a);}
            else if(a->mode==APP_ADD_LEN){a->add_dur_min=add_lens[cur%10];
                open_add_confirm(a,g->tick_occ);}
            else if(a->mode==APP_ADD_CODE){
                if(!strcmp(it,"new..."))open_wheel(a,APP_ADD_CODE);
                else{snprintf(a->add_code,8,"%s",
                        !strcmp(it,"-- none --")?"":it);open_add_day(a);}}
            else if(a->mode==APP_CODE_LIST||a->mode==APP_CORRECT){
                if(!strcmp(it,"new..."))open_wheel(a,a->mode);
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
                else if(!strcmp(it,"ADD REPORTED"))start_add(a,1,g->tick_occ);
                else if(!strcmp(it,"ADD PLANNED"))start_add(a,0,g->tick_occ);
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
                else if(!strcmp(it,"EXPORT")||!strcmp(it,"ARCHIVE")){
                    a->nav_parent=APP_DAY;a->nav_cursor=cur;
                    a->mode=APP_EXPORT;}
                else if(!strcmp(it,"CLOCK SET")){
                    a->clock_requested=1;
                    a->face_view=UI_FACE_CLOCK_SET;
                    a->nav_parent=APP_DAY;a->nav_cursor=cur;
                    a->mode=APP_FACE;}
                else{a->face_view=UI_FACE_REOPEN_DAY;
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
            } else{ /* NEARBY: pick peer -> one -> ask */
                if(!strcmp(it,"none heard"))go_back(a);
                else{int pi=-1,k,seen=0;
                    for(k=0;k<BONJOUR_MAX_PEERS;k++)
                        if(a->bj.peers[k].used){
                            if(seen==(int)cur){pi=k;break;} seen++;}
                    a->bj.selected=pi;
                    a->face_view=UI_FACE_NEARBY_ONE;
                    a->nav_parent=APP_NEARBY;a->nav_cursor=cur;
                    a->mode=APP_FACE;}}
        }
        return; }
    if(a->mode==APP_ADD_CONFIRM){
        if(g->kind==G_RHOLD){
            uint32_t wall=0; long delta=0;
            if(add_claimed(a,g->tick_occ,&wall,&delta)&&
               (a->add_reported?delta<=0:delta>0)){
                if(babb_entry_span(a->core,
                        a->add_reported?BABB_REPORTED:BABB_PROJECTED,
                        (babb_class)a->add_cls,a->add_code,wall,
                        a->tz_offset_min,a->add_dur_min,
                        g->tick_occ,g->tick_commit)){
                    if(a->add_code[0])
                        snprintf(a->selected_code,8,"%s",a->add_code);
                    a->mode=APP_NORMAL; return; }
            }
            open_add_confirm(a,g->tick_occ); /* note explains refusal */
        } else if(g->kind==G_LHOLD||g->kind==G_BOTH1)go_back(a);
        return; }
    if(a->mode==APP_FACE){
        if(a->face_view==UI_FACE_NEARBY_ONE&&g->kind==G_RHOLD){
            if(bonjour_ask(&a->bj,a->bj.selected,
                           BONJOUR_OFFER_HELLO)==0)
                a->face_view=UI_FACE_NEARBY_WAITING;
            return; }
        if(a->face_view==UI_FACE_NEARBY_ASKED){
            if(g->kind==G_RHOLD){
                bonjour_answer(&a->bj,1,60,g->tick_occ);
                a->face_view=UI_FACE_NEARBY_GRANTED; return; }
            if(g->kind==G_LHOLD){
                bonjour_answer(&a->bj,0,0,g->tick_occ);
                go_back(a); return; } }
        if(g->kind==G_LHOLD||g->kind==G_BOTH1)go_back(a);
        return; }
    if(a->mode==APP_DAY_CLOSE){
        if(g->kind==G_RHOLD){babb_tray_close(a->core);
            babb_session_mark(a->core,BABB_SESSION_CLOSE,BABB_ENACTED,
                              g->tick_occ,g->tick_commit);
            a->day_closed=1;a->session_open=0;a->mode=APP_LOCKED;}
        else if(g->kind==G_LHOLD||g->kind==G_BOTH1)go_back(a);
        return; }
    if(a->mode==APP_LOCKED){ if(g->kind==G_BOTH_HOLD){
        /* Reopen is a reported mark, never a deletion. */
        babb_session_mark(a->core,BABB_SESSION_REOPEN,BABB_REPORTED,
                          g->tick_occ,g->tick_commit);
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
      if(a->clock_requested){a->clock_requested=0;
          a->face_view=UI_FACE_CLOCK_SET;
          a->nav_parent=APP_DAY;a->nav_cursor=2;a->mode=APP_FACE;}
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
    case APP_ADD_KIND:case APP_ADD_CODE:case APP_ADD_DAY:
    case APP_ADD_HOUR:case APP_ADD_MIN:case APP_ADD_LEN:
    case APP_ADD_CONFIRM:return a->add_reported?"MENU>REPORT":"MENU>PLAN";
    case APP_REST_SELECT:case APP_REST_SPAN:return "HOME>REST";
    case APP_NEW_CODE:return "CODE>NEW";
    case APP_GENESIS:return "START>GENESIS";
    case APP_EXPORT:return "DAY>EXPORT";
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
    case APP_ADD_KIND:case APP_ADD_CODE:case APP_ADD_DAY:
    case APP_ADD_HOUR:case APP_ADD_MIN:case APP_ADD_LEN:
    case APP_ADD_CONFIRM:return UI_FACE_ADD_ENTRY;
    case APP_FACE:return a->face_view;
    case APP_NEW_CODE:return UI_FACE_NEW_CODE;
    case APP_GENESIS:return UI_FACE_GENESIS;
    case APP_WAKE:return UI_FACE_WAKE;
    case APP_EXPORT:return UI_FACE_EXPORT;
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
    ctx->archived=a->archived;
    ctx->wheel_code=a->wheel_code;
    ctx->wheel_char=wheel_chars[a->wheel_idx];
    ctx->tz_offset_min=a->tz_offset_min;
    if(a->wall_epoch_min&&a->anchor_boot==a->core->boot_id&&
       now>=a->anchor_tick)
        ctx->now_wall_epoch_min=a->wall_epoch_min+
            (uint32_t)((now-a->anchor_tick)/60000);
    ctx->totals_window=a->totals_window;
    ctx->path=app_nav_path(a);
    ctx->entry_reported=a->add_reported;
    ctx->entry_step=a->mode==APP_ADD_KIND?"KIND":a->mode==APP_ADD_CODE?"CODE":
        a->mode==APP_ADD_DAY?"DAY":a->mode==APP_ADD_HOUR?"HOUR":
        a->mode==APP_ADD_MIN?"MIN":a->mode==APP_ADD_LEN?"LENGTH":"SAVE";
    ctx->entry_when=a->add_when; ctx->entry_len=a->add_len;
    ctx->entry_note=a->add_note;
    if(a->mode>=APP_ADD_KIND&&a->mode<=APP_ADD_CONFIRM){
        ctx->selected_cls=a->add_cls;
        ctx->selected_code=a->add_code[0]?a->add_code:0; }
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
