#include "ui.h"
#include "view.h"
#include <string.h>
#include <stdio.h>
static const char *face_names[]={"","START","START","NO LOG","MAKE LOG",
"READY","POWER BACK","WAKE","SLEEP","SLEEP","ARCHIVED","UPDATED",
"NO CLOCK","TODAY","MENU","COUNTING","LAP","HELD","REST?","REST",
"BREAK","OVER","PICK CODE","TAG","CODES","TOTALS","BY CODE","BY TAG",
"COMBO","MASTER","ALL TIME","THIS WEEK","THIS MONTH","NEARBY","NEARBY",
"NEARBY","ASK","WAITING","ASKED","GRANTED","CLOSE DAY?","CLOSED",
"REOPEN","CLOCK SET","NO LOG","LOG FULL","LEGEND","GESTURES","ADD",
"NEW CODE","GENESIS","EXPORT"};
const char *ui_face_name(ui_face f){return (f>=1&&f<=51)?face_names[f]:"?";}
static const char *icon_names[]={"menu","home","back","next","pick","new",
"lap","totals","code","tag","profile","seal","check","reported","planned",
"clock","anchor","log-ok","log-full","log-no","export","archive","lock",
"sleep","battery","warning","over","waiting","power","update","nearby",
"day-close"};
const char *ui_icon_name(ui_icon i){return (i>=0&&i<IC_COUNT)?icon_names[i]:"?";}
void ui_fmt_dur(uint64_t ms,char*buf,unsigned cap){
    uint64_t s=ms/1000;
    snprintf(buf,cap,"%llu:%02llu:%02llu",(unsigned long long)(s/3600),
      (unsigned long long)((s/60)%60),(unsigned long long)(s%60));}
static void fmt_min(uint64_t ms,char*buf,unsigned cap){
    snprintf(buf,cap,"%llum",(unsigned long long)(ms/60000));}
void ui_list_init(ui_list*l,const char*const*items,unsigned n){
    unsigned i; memset(l,0,sizeof *l);
    if(n>UI_LIST_MAX)n=UI_LIST_MAX;
    l->n=n;
    for(i=0;i<n;i++){snprintf(l->items[i],UI_ITEM_LEN,"%s",items[i]);l->icons[i]=-1;}}
void ui_list_gesture(ui_list*l,gesture_kind k){
    if(l->result!=UI_LIST_ACTIVE||!l->n)return;
    switch(k){
    case G_R1: l->cursor=(l->cursor+1)%l->n; break;
    case G_L1: l->cursor=(l->cursor+l->n-1)%l->n; break;
    case G_RHOLD: l->result=UI_LIST_PICKED; break;
    case G_LHOLD: case G_BOTH1: l->result=UI_LIST_LEFT; break;
    default: break; } }
/* Span accumulation for code/tag/combo totals. Two-pass in one
 * replay: spans keep begin seq; facet (tray tag or correction,
 * D-18) citing that seq supersedes assoc, latest wins, even for
 * closed spans. Held segments never accrue. by_code/combo use
 * facet-resolved assoc; by_tag uses facet assoc only (NO TAG). */
typedef struct{uint32_t inst,seq;uint64_t seg,accum;int cls,state;/*0 open 1 held 2 done*/
    char assoc[8],tag[8];int has_tag;} span;
static void add_row(ui_total_row*rows,unsigned max,unsigned*nr,const char*key,uint64_t d){
    unsigned r;for(r=0;r<*nr;r++)if(!strcmp(rows[r].key,key))break;
    if(r==*nr&&*nr<max){snprintf(rows[*nr].key,20,"%s",key);(*nr)++;}
    if(r<max)rows[r].ms+=d;}
static unsigned totals_impl(const babb_core*c,uint64_t eval,ui_total_row*rows,unsigned max,int kind){
    static span sp[128]; unsigned nsp=0,nr=0,j; size_t i;
    memset(sp,0,sizeof sp); memset(rows,0,sizeof *rows*max);
    for(i=0;i<c->n_marks;i++){const babb_mark*m=&c->marks[i];span*t=0;
        if(m->stratum==BABB_PROJECTED)continue;
        for(j=0;j<nsp;j++)if(sp[j].inst==m->instance)t=&sp[j];
        if(m->phase==BABB_BEGIN&&!t&&nsp<128){t=&sp[nsp++];t->inst=m->instance;
            t->seq=m->seq;t->seg=m->tick_occ;t->cls=m->cls;
            snprintf(t->assoc,8,"%s",m->assoc);
            if(m->stratum==BABB_REPORTED&&m->provided_min){
                t->accum=(uint64_t)m->provided_min*60000;t->state=2;}}
        else if(m->phase==BABB_LAP){
            if(t&&t->state==0)t->accum+=m->tick_occ>t->seg?m->tick_occ-t->seg:0;
            if(t)t->state=2;
            if(nsp<128){t=&sp[nsp++];t->inst=m->instance2;t->seq=m->seq;
                t->seg=m->tick_occ;t->cls=m->cls;
                snprintf(t->assoc,8,"%s",m->assoc);}}
        else if(m->phase==BABB_FACET){
            for(j=0;j<nsp;j++)if(sp[j].seq==m->cite){
                snprintf(sp[j].assoc,8,"%s",m->assoc);
                snprintf(sp[j].tag,8,"%s",m->assoc);sp[j].has_tag=1;}}
        else if(t&&m->phase==BABB_SUSPEND&&t->state==0){
            t->accum+=m->tick_occ>t->seg?m->tick_occ-t->seg:0;t->state=1;}
        else if(t&&m->phase==BABB_RESUME&&t->state==1){
            t->seg=m->tick_occ;t->state=0;}
        else if(t&&(m->phase==BABB_END||m->phase==BABB_DISPOSITION)&&t->state!=2){
            if(t->state==0)t->accum+=m->tick_occ>t->seg?m->tick_occ-t->seg:0;
            t->state=2;}}
    for(j=0;j<nsp;j++){uint64_t d=sp[j].accum;char key[20];
        if(sp[j].state==0&&eval>sp[j].seg)d+=eval-sp[j].seg;
        if(kind==2)snprintf(key,20,"%s %s",sp[j].assoc[0]?sp[j].assoc:"NO CODE",
                            babb_class_name(sp[j].cls));
        else if(kind==1)snprintf(key,20,"%s",sp[j].has_tag&&sp[j].tag[0]?sp[j].tag:"NO TAG");
        else snprintf(key,20,"%s",sp[j].assoc[0]?sp[j].assoc:"NO CODE");
        add_row(rows,max,&nr,key,d);}
    return nr;}
unsigned ui_totals_by_code(const babb_core*c,uint64_t e,ui_total_row*r,unsigned m){return totals_impl(c,e,r,m,0);}
unsigned ui_totals_by_tag(const babb_core*c,uint64_t e,ui_total_row*r,unsigned m){return totals_impl(c,e,r,m,1);}
unsigned ui_totals_combo(const babb_core*c,uint64_t e,ui_total_row*r,unsigned m){return totals_impl(c,e,r,m,2);}
/* Wall placement of a span start: entry spans carry claimed
 * wall; punched spans place via any anchor in the same boot
 * (wall = anchor wall + tick delta). 0 = unplaced. */
static uint32_t span_wall(const babb_core*c,const babb_mark*m){
    size_t i;
    if(m->wall_epoch_min&&(m->stratum!=BABB_ENACTED))return m->wall_epoch_min;
    for(i=0;i<c->n_marks;i++){const babb_mark*a=&c->marks[i];
        if(a->phase==BABB_ANCHOR&&a->boot_id==m->boot_id&&a->wall_epoch_min){
            long w=(long)a->wall_epoch_min+
                (long)((int64_t)m->tick_occ-(int64_t)a->tick_occ)/60000;
            return w>0?(uint32_t)w:0;}}
    return 0;}
static void civil2(long days,int*y,unsigned*mo,unsigned*d){
    long z=days+719468,era=(z>=0?z:z-146096)/146097;
    unsigned doe=(unsigned)(z-era*146097);
    unsigned yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
    long yy=(long)yoe+era*400; unsigned doy=doe-(365*yoe+yoe/4-yoe/100);
    unsigned mp=(5*doy+2)/153;
    *d=doy-(153*mp+2)/5+1;*mo=mp<10?mp+3:mp-9;*y=(int)(yy+(*mo<=2));}
void ui_totals_window(const babb_core*c,uint64_t eval,int window,
                      uint32_t now_wall,int tz,
                      uint64_t by_class[BABB_CLASS_COUNT],
                      uint64_t *unplaced){
    /* Reuse span replay via totals_impl-like walk: durations per
     * span, then filter by placed start wall. */
    static span sp[128]; static uint32_t spwall[128];
    unsigned nsp=0,j; size_t i; long now_local,lo=0,hi=0;
    memset(sp,0,sizeof sp);memset(spwall,0,sizeof spwall);
    memset(by_class,0,sizeof(uint64_t)*BABB_CLASS_COUNT);
    if(unplaced)*unplaced=0;
    for(i=0;i<c->n_marks;i++){const babb_mark*m=&c->marks[i];span*t=0;
        if(m->stratum==BABB_PROJECTED)continue;
        for(j=0;j<nsp;j++)if(sp[j].inst==m->instance)t=&sp[j];
        if(m->phase==BABB_BEGIN&&!t&&nsp<128){t=&sp[nsp];
            spwall[nsp]=span_wall(c,m);nsp++;
            t->inst=m->instance;t->seq=m->seq;t->seg=m->tick_occ;
            t->cls=m->cls;snprintf(t->assoc,8,"%s",m->assoc);
            if(m->stratum==BABB_REPORTED&&m->provided_min){
                t->accum=(uint64_t)m->provided_min*60000;t->state=2;}}
        else if(m->phase==BABB_LAP){
            if(t&&t->state==0)t->accum+=m->tick_occ>t->seg?m->tick_occ-t->seg:0;
            if(t)t->state=2;
            if(nsp<128){t=&sp[nsp];spwall[nsp]=span_wall(c,m);nsp++;
                t->inst=m->instance2;t->seq=m->seq;t->seg=m->tick_occ;
                t->cls=m->cls;snprintf(t->assoc,8,"%s",m->assoc);}}
        else if(t&&m->phase==BABB_SUSPEND&&t->state==0){
            t->accum+=m->tick_occ>t->seg?m->tick_occ-t->seg:0;t->state=1;}
        else if(t&&m->phase==BABB_RESUME&&t->state==1){
            t->seg=m->tick_occ;t->state=0;}
        else if(t&&(m->phase==BABB_END||m->phase==BABB_DISPOSITION)&&t->state!=2){
            if(t->state==0)t->accum+=m->tick_occ>t->seg?m->tick_occ-t->seg:0;
            t->state=2;}}
    now_local=(long)now_wall+tz;
    if(window==0){lo=(now_local/1440)*1440;hi=lo+1440;}
    else if(window==1){long day=now_local/1440;
        long dow=((day+3)%7+7)%7; /* 1970-01-01 Thu; Mon=0 */
        lo=(day-dow)*1440;hi=lo+7*1440;}
    else if(window==2){int y;unsigned mo,d;
        civil2(now_local/1440,&y,&mo,&d);(void)d;
        /* days from civil (Hinnant) for month start/end */
        {int yy=y-(mo<=2);unsigned era=(unsigned)(yy>=0?yy:yy-399)/400;
         unsigned yoe=(unsigned)(yy-(int)era*400);
         unsigned mp=mo>2?mo-3:mo+9;
         unsigned doy=(153*mp+2)/5;
         unsigned doe=yoe*365+yoe/4-yoe/100+doy;
         lo=((long)era*146097+(long)doe-719468)*1440;
         mo++;if(mo>12){mo=1;y++;}
         yy=y-(mo<=2);era=(unsigned)(yy>=0?yy:yy-399)/400;
         yoe=(unsigned)(yy-(int)era*400);mp=mo>2?mo-3:mo+9;
         doy=(153*mp+2)/5;doe=yoe*365+yoe/4-yoe/100+doy;
         hi=((long)era*146097+(long)doe-719468)*1440;}}
    for(j=0;j<nsp;j++){uint64_t dur=sp[j].accum;long w;
        if(sp[j].state==0&&eval>sp[j].seg)dur+=eval-sp[j].seg;
        if(window>=3||!now_wall){by_class[sp[j].cls]+=dur;continue;}
        if(!spwall[j]){if(unplaced)*unplaced+=dur;continue;}
        w=(long)spwall[j]+tz;
        if(w>=lo&&w<hi)by_class[sp[j].cls]+=dur;}
}
unsigned ui_code_list(const babb_core*c,const char*const*codes,unsigned nc,
                      char items[][UI_ITEM_LEN],unsigned max){
    unsigned n=0; size_t i;
    if(max<2)return 0;
    snprintf(items[n++],UI_ITEM_LEN,"-- none --");
    /* recent first from marks, newest assoc first, dedup */
    for(i=c->n_marks;i-- >0 && n<max-1;){const char*a=c->marks[i].assoc;unsigned j;int seen=0;
        if(!a[0])continue;
        for(j=0;j<n;j++)if(!strcmp(items[j],a))seen=1;
        if(!seen)snprintf(items[n++],UI_ITEM_LEN,"%s",a);}
    {unsigned k;for(k=0;k<nc&&n<max-1;k++){unsigned j;int seen=0;
        for(j=0;j<n;j++)if(!strcmp(items[j],codes[k]))seen=1;
        if(!seen)snprintf(items[n++],UI_ITEM_LEN,"%s",codes[k]);}}
    if(n<max)snprintf(items[n++],UI_ITEM_LEN,"new...");
    return n;}
static uint16_t fam_color(ui_face f){
    if(f<=7||f==10||f==11)return 0x07FF;      /* teal launch */
    if(f==8||f==9)return 0x39FF;              /* indigo sleep */
    if(f<=14)return 0x07E0;                   /* green home/menu */
    if(f<=17)return 0xFD20;                   /* amber punch/held */
    if(f<=21)return 0x001F;                   /* blue rest */
    if(f<=24)return 0xF81F;                   /* pink tag/code */
    if(f<=32)return 0x87E0;                   /* lime totals */
    if(f<=39)return 0x07FF;                   /* cyan nearby */
    if(f<=43)return 0xFC00;                   /* orange lock/clock */
    if(f>=48)return 0xF81F;                   /* pink entry/genesis */
    return 0xF800;}                           /* red fault */
static ui_icon fam_icon(ui_face f){
    switch(f){
    case UI_FACE_START_HOLD: case UI_FACE_START_AUTO: return IC_SEAL;
    case UI_FACE_LAUNCH_NO_LOG: case UI_FACE_NO_LOG: return IC_LOG_NO;
    case UI_FACE_MAKE_LOG: case UI_FACE_LOG_MADE: return IC_LOG_OK;
    case UI_FACE_POWER_BACK: return IC_POWER;
    case UI_FACE_WAKE: case UI_FACE_HOME_NO_CLOCK:
    case UI_FACE_HOME_TODAY: return IC_HOME;
    case UI_FACE_SLEEP_IDLE: case UI_FACE_SLEEP_RUNNING:
    case UI_FACE_REST: case UI_FACE_BREAK: return IC_SLEEP;
    case UI_FACE_ARCHIVED: return IC_ARCHIVE;
    case UI_FACE_UPDATED: return IC_UPDATE;
    case UI_FACE_MENU: return IC_MENU;
    case UI_FACE_COUNTING: return IC_SEAL;
    case UI_FACE_LAP: return IC_LAP;
    case UI_FACE_HELD: case UI_FACE_TAG_WAITING:
    case UI_FACE_NEARBY_WAITING: return IC_WAITING;
    case UI_FACE_REST_OR_BREAK: return IC_SLEEP;
    case UI_FACE_BREAK_OVER: return IC_OVER;
    case UI_FACE_PICK_CODE: case UI_FACE_CODES_READ: return IC_CODE;
    case UI_FACE_TOTALS_TODAY: case UI_FACE_TOTALS_CODE:
    case UI_FACE_TOTALS_TAG: case UI_FACE_TOTALS_COMBO:
    case UI_FACE_MASTER_PICK: case UI_FACE_MASTER_ALL:
    case UI_FACE_MASTER_WEEK: case UI_FACE_MASTER_MONTH: return IC_TOTALS;
    case UI_FACE_NEARBY_LOOKING: case UI_FACE_NEARBY_LIST:
    case UI_FACE_NEARBY_ONE: case UI_FACE_NEARBY_ASK:
    case UI_FACE_NEARBY_ASKED: case UI_FACE_NEARBY_GRANTED: return IC_NEARBY;
    case UI_FACE_CLOSE_DAY: return IC_DAY_CLOSE;
    case UI_FACE_DAY_CLOSED: case UI_FACE_REOPEN_DAY: return IC_LOCK;
    case UI_FACE_CLOCK_SET: return IC_ANCHOR;
    case UI_FACE_LEGEND: return IC_SEAL;
    case UI_FACE_GESTURES: return IC_MENU;
    case UI_FACE_LOG_FULL: return IC_LOG_FULL;
    case UI_FACE_ADD_ENTRY: return IC_REPORTED;
    case UI_FACE_NEW_CODE: return IC_CODE;
    case UI_FACE_GENESIS: return IC_SEAL;
    case UI_FACE_EXPORT: return IC_EXPORT;
    default: return IC_WARNING;}}
static void L(ui_model*o,int i,const char*s){snprintf(o->lines[i],32,"%s",s);}
static void Lf(ui_model*o,int i,const char*fmt,const char*a){
    snprintf(o->lines[i],32,fmt,a);}
void ui_build(ui_face face,const babb_core*c,const ui_context*ctx,
              const ui_list*list,ui_model*out){
    babb_totals t; char b1[24],b2[24];
    memset(out,0,sizeof *out); out->face=face;
    out->icon=fam_icon(face); out->color565=fam_color(face);
    out->bonjour_stub=(face>=33&&face<=39);
    snprintf(out->state,sizeof out->state,"%s",face==UI_FACE_COUNTING||face==UI_FACE_LAP?"WORK":face==UI_FACE_POWER_BACK?"POWER":face==UI_FACE_HOME_NO_CLOCK?"NO CLOCK":face==UI_FACE_REST_OR_BREAK?"REST?":face==UI_FACE_PICK_CODE?"CODE":face==UI_FACE_TOTALS_TODAY||face==UI_FACE_TOTALS_CODE||face==UI_FACE_TOTALS_TAG||face==UI_FACE_TOTALS_COMBO?"TOTALS":face==UI_FACE_MASTER_WEEK?"WEEK":face==UI_FACE_MASTER_MONTH?"MONTH":face==UI_FACE_CLOSE_DAY?"CLOSE?":face==UI_FACE_CLOCK_SET?"CLOCK":face==UI_FACE_MAKE_LOG?"MAKE LOG":face==UI_FACE_ADD_ENTRY?(ctx->entry_reported?"REPORTED":"PLANNED"):ui_face_name(face));
    snprintf(out->header_time,sizeof out->header_time,"%.5s",ctx->anchored&&ctx->time_str?ctx->time_str:"--:--");
    out->token=UI_TOKEN_PUNCHED; snprintf(out->token_label,16,"PUNCHED");
    snprintf(out->now,sizeof out->now,"NOW %.5s",
        ctx->anchored&&ctx->time_str?ctx->time_str:"--:--");
    snprintf(out->selected,sizeof out->selected,"SELECTED %s",
        ctx->selected_cls>=0?babb_class_name(ctx->selected_cls):"--");
    snprintf(out->title,sizeof out->title,"%s",ui_face_name(face));
    snprintf(out->path,sizeof out->path,"%s",ctx->path?ctx->path:"HOME");
    snprintf(out->hint,sizeof out->hint,"L work both menu");
    if(c)babb_fold(c,ctx->eval_tick,&t); else memset(&t,0,sizeof t);
    if(list){out->list=*list;out->has_list=1;}
    switch(face){
    case UI_FACE_START_HOLD: L(out,0,"BABB");L(out,1,"hold both");
        snprintf(out->hint,36,"both-hold");break;
    case UI_FACE_START_AUTO: L(out,0,"BABB");break;
    case UI_FACE_LAUNCH_NO_LOG: L(out,0,"LOG NONE");L(out,1,"can't record");
        L(out,2,"make log first");break;
    case UI_FACE_MAKE_LOG: L(out,0,"plug in");L(out,1,"hold both here");
        L(out,2,"clock by USB");break;
    case UI_FACE_LOG_MADE: L(out,0,"LOG OK");L(out,1,"ready to punch");break;
    case UI_FACE_POWER_BACK: L(out,0,"LOG CHECKED");
        Lf(out,1,"LAST %s",ctx->last_punch?ctx->last_punch:"--");
        L(out,2,"WAITING ON YOU");snprintf(out->status,20,"OFF TIME ?");break;
    case UI_FACE_WAKE: L(out,0,"clock set");L(out,1,"work counted");break;
    case UI_FACE_SLEEP_IDLE:
        snprintf(out->big,24,"%.5s",ctx->anchored&&ctx->time_str?ctx->time_str:"--:--");
        L(out,0,ctx->date_str?ctx->date_str:"");break;
    case UI_FACE_SLEEP_RUNNING:
        ui_fmt_dur(t.run_ms,out->big,sizeof out->big);
        snprintf(out->lines[0],32,"%s %.10s",
            ctx->selected_cls>=0?babb_class_name(ctx->selected_cls):"WORK",
            ctx->selected_code?ctx->selected_code:"");
        L(out,1,ctx->date_str?ctx->date_str:"");break;
    case UI_FACE_ARCHIVED: L(out,0,"export done");L(out,1,"room made");
        snprintf(out->lines[2],32,"PUNCH # %u",ctx->punch_no);break;
    case UI_FACE_UPDATED: L(out,0,"new software");L(out,1,"log checked");
        L(out,2,"settings kept");break;
    case UI_FACE_HOME_NO_CLOCK: L(out,0,"CLOCK NOT SET");
        L(out,1,"plug in to set");goto home_common;
    case UI_FACE_HOME_TODAY: L(out,0,"[ TODAY ]");
      home_common:
        snprintf(out->status,sizeof out->status,"RUN x%u HELD x%u",t.open_instances,t.suspended_instances);
        snprintf(out->lines[3],32,"PUNCH # %u",ctx->punch_no);
        Lf(out,4,"LAST %s",ctx->last_punch?ctx->last_punch:"--");
        L(out,5,"LOG OK");break;
    case UI_FACE_MENU: if(!out->has_list){static const char*mi[]=
        {"TODAY","TOTALS","CODE","ADD REPORTED","ADD PLANNED",
         "NEARBY","DAY","HELP"};
        ui_list_init(&out->list,mi,8);out->has_list=1;
        out->list.icons[0]=IC_LAP;out->list.icons[1]=IC_TOTALS;
        out->list.icons[2]=IC_CODE;out->list.icons[3]=IC_REPORTED;
        out->list.icons[4]=IC_PLANNED;out->list.icons[5]=IC_NEARBY;
        out->list.icons[6]=IC_DAY_CLOSE;out->list.icons[7]=IC_SEAL;}
        snprintf(out->hint,36,"Rh pick both back");break;
    case UI_FACE_COUNTING: case UI_FACE_LAP:
        ui_fmt_dur(t.run_ms,out->big,sizeof out->big);
        snprintf(out->status,sizeof out->status,"RUN x%u HELD x%u",
            t.open_instances,t.suspended_instances);
        Lf(out,0,"CODE %s",ctx->selected_code?ctx->selected_code:"NO CODE");
        snprintf(out->lines[1],32,"PUNCH # %u",ctx->punch_no);
        snprintf(out->hint,36,face==UI_FACE_LAP?"lap sealed":"L lap both menu");
        break;
    case UI_FACE_HELD: L(out,0,"HELD");L(out,1,"WAITING ON YOU");
        snprintf(out->status,20,"HELD x%u",t.suspended_instances);
        snprintf(out->hint,36,out->has_list?"Rh pick both back":"R resume both menu");break;
    case UI_FACE_REST_OR_BREAK:
        if(out->has_list){L(out,0,"SET SPAN");
            snprintf(out->hint,36,"Rh pick both back");}
        else{L(out,0,"L REST");L(out,1,"R BREAK");
            snprintf(out->hint,36,"both back cancels");}break;
    case UI_FACE_REST: case UI_FACE_BREAK: case UI_FACE_BREAK_OVER:{
        uint64_t set=(uint64_t)ctx->rest_set_min*60000;
        ui_fmt_dur(ctx->rest_elapsed_ms,out->big,sizeof out->big);
        if(set){fmt_min(set,b1,sizeof b1);snprintf(out->lines[0],32,"SET %s",b1);
            if(ctx->rest_elapsed_ms<set){ui_fmt_dur(set-ctx->rest_elapsed_ms,b1,sizeof b1);
                snprintf(out->lines[1],32,"LEFT %s",b1);}
            else{ui_fmt_dur(ctx->rest_elapsed_ms-set,b1,sizeof b1);
                snprintf(out->lines[1],32,"OVER +%s",b1);}}
        else{L(out,0,"SET --");L(out,1,"LEFT --");}
        break;}
    case UI_FACE_PICK_CODE: snprintf(out->hint,36,"Rh pick both back");L(out,0,"letter company");
        L(out,1,"number work");break;
    case UI_FACE_TAG_WAITING:
        Lf(out,0,"TAG %s ?",ctx->selected_code?ctx->selected_code:"--");
        snprintf(out->lines[1],32,"LEFT %llus",
            (unsigned long long)((ctx->tag_wait_left_ms+999)/1000));
        snprintf(out->hint,36,"both menu CODE");break;
    case UI_FACE_CODES_READ: L(out,0,"G-07");L(out,1,"G company");
        L(out,2,"07 work");break;
    case UI_FACE_TOTALS_TODAY: case UI_FACE_MASTER_ALL:
    case UI_FACE_MASTER_WEEK: case UI_FACE_MASTER_MONTH:{
        int i; const char*win=face==UI_FACE_TOTALS_TODAY?"TODAY":
            face==UI_FACE_MASTER_WEEK?"THIS WEEK":
            face==UI_FACE_MASTER_MONTH?"THIS MONTH":"ALL TIME";
        L(out,0,win);
        {uint64_t bc[BABB_CLASS_COUNT],unp=0;int win_i=
            face==UI_FACE_TOTALS_TODAY?0:face==UI_FACE_MASTER_WEEK?1:
            face==UI_FACE_MASTER_MONTH?2:3;
         ui_totals_window(c,ctx->eval_tick,win_i,
             ctx->now_wall_epoch_min,ctx->tz_offset_min,bc,&unp);
         for(i=0;i<6;i++)t.by_class_ms[i]=bc[i];
         t.work_incl_related_ms=bc[BABB_WORK]+bc[BABB_RELATED];
         if(unp&&win_i<3)L(out,6,"unplaced not in");}
        for(i=0;i<6;i++){fmt_min(t.by_class_ms[i],b1,sizeof b1);
            snprintf(out->lines[1+i>6?6:1+i],32,"%s %s",babb_class_name(i),b1);}
        fmt_min(t.work_incl_related_ms,b2,sizeof b2);
        /* WORK+REL replaces last line note in hint */
        snprintf(out->hint,36,"WORK+REL %.10s",b2);
        if(!ctx->now_wall_epoch_min&&face!=UI_FACE_MASTER_ALL)
            L(out,6,"clock not set");
        break;}
    case UI_FACE_TOTALS_CODE: case UI_FACE_TOTALS_TAG:
    case UI_FACE_TOTALS_COMBO:{
        ui_total_row rows[UI_LINES]; unsigned nr,i;
        nr=face==UI_FACE_TOTALS_COMBO?ui_totals_combo(c,ctx->eval_tick,rows,UI_LINES)
           :face==UI_FACE_TOTALS_TAG?ui_totals_by_tag(c,ctx->eval_tick,rows,UI_LINES)
                                     :ui_totals_by_code(c,ctx->eval_tick,rows,UI_LINES);
        if(!nr)L(out,0,"NO CODE 0m");
        out->dense=1;
        for(i=0;i<nr&&i<UI_DENSE_ROWS-2;i++){fmt_min(rows[i].ms,b1,sizeof b1);
            out->dense_rows[i].sym=-1;
            snprintf(out->dense_rows[i].label,16,"%.15s",rows[i].key);
            snprintf(out->dense_rows[i].value,16,"%.15s",b1);}
        out->n_dense=i<UI_DENSE_ROWS-2?i:UI_DENSE_ROWS-2;
        L(out,0,"held separate");
        snprintf(out->hint,36,"held separate");
        break;}
    case UI_FACE_MASTER_PICK: if(!out->has_list){static const char*mi[]=
        {"TODAY","BY CODE","BY TAG","COMBO","THIS WEEK","THIS MONTH","ALL TIME"};
        ui_list_init(&out->list,mi,7);out->has_list=1;
        {int i;for(i=0;i<7;i++)out->list.icons[i]=IC_TOTALS;}}
        snprintf(out->hint,36,"Rh pick both back");
        break;
    case UI_FACE_NEARBY_LOOKING: L(out,0,"looking...");L(out,1,"shares nothing");
        L(out,2,"view only");break;
    case UI_FACE_NEARBY_LIST: if(!out->has_list){static const char*mi[]=
        {"BB-12 bench","G-07 yard"};ui_list_init(&out->list,mi,2);out->has_list=1;
        out->list.icons[0]=IC_NEARBY;out->list.icons[1]=IC_NEARBY;}
        snprintf(out->hint,36,"Rh pick both back");
        break;
    case UI_FACE_NEARBY_ONE: L(out,0,"BB-12 bench");L(out,1,"offers clock/log");
        L(out,2,"view only");break;
    case UI_FACE_NEARBY_ASK: L(out,0,"ask hello?");L(out,1,"say what for");
        L(out,2,"nothing sent");break;
    case UI_FACE_NEARBY_WAITING: L(out,0,"waiting...");
        L(out,1,"silence no yes");break;
    case UI_FACE_NEARBY_ASKED: L(out,0,"hello asked");
        L(out,1,"scope today");snprintf(out->hint,36,"Rh yes Lh no");break;
    case UI_FACE_NEARBY_GRANTED: L(out,0,"granted today");
        L(out,1,"then it ends");break;
    case UI_FACE_CLOSE_DAY:
        fmt_min(t.work_incl_related_ms,b1,sizeof b1);
        snprintf(out->lines[0],32,"WORK+REL %.18s",b1);
        snprintf(out->lines[1],32,"HELD x%u open",t.suspended_instances);
        snprintf(out->hint,36,"Rh close both back");break;
    case UI_FACE_DAY_CLOSED: L(out,0,"day closed");L(out,1,"sealed for export");
        snprintf(out->hint,36,"both-hold reopen");break;
    case UI_FACE_REOPEN_DAY:
        if(ctx->day_closed){L(out,0,"day is closed");
            L(out,1,"both-hold reopen");}
        else{L(out,0,"day is open");L(out,1,"nothing to reopen");}
        snprintf(out->hint,36,"both back");break;
    case UI_FACE_CLOCK_SET:
        if(ctx->anchored){L(out,0,"CLOCK SET");
            Lf(out,1,"NOW %s",ctx->time_str?ctx->time_str:"--:--");}
        else{L(out,0,"CLOCK NOT SET");L(out,1,"plug in USB");
            L(out,2,"run babb-sync");}
        snprintf(out->hint,36,"both back");break;
    case UI_FACE_EXPORT:
        L(out,0,"plug in USB");L(out,1,"babb-sync export");
        L(out,2,ctx->archived?"archived ok":"then archive");
        snprintf(out->hint,36,"both back");break;
    case UI_FACE_GENESIS:
        L(out,0,"new log");L(out,1,"confirm birth");
        L(out,2,"hold both make");
        snprintf(out->hint,36,"both-hold makes log");break;
    case UI_FACE_NEW_CODE:
        snprintf(out->big,24,"%c",ctx->wheel_char?ctx->wheel_char:'A');
        Lf(out,0,"CODE %s",ctx->wheel_code&&ctx->wheel_code[0]
            ?ctx->wheel_code:"-");
        L(out,1,"Rh add ok");
        snprintf(out->hint,36,"R/L spin Lh del");break;
    case UI_FACE_NO_LOG: L(out,0,"CAN'T RECORD");L(out,1,"NO LOG");
        L(out,2,"no RAM punches");
        snprintf(out->hint,36,"plug in USB");break;
    case UI_FACE_LOG_FULL: L(out,0,"CAN'T RECORD");L(out,1,"LOG FULL");
        L(out,2,"export first");
        snprintf(out->hint,36,"plug in USB");break;
    case UI_FACE_LEGEND: /* symbol = kind; words on punch faces */
        out->dense=1;
        {int i;for(i=0;i<6;i++){out->dense_rows[i].sym=i;
            out->dense_rows[i].token=UI_TOKEN_PUNCHED;
            snprintf(out->dense_rows[i].label,16,"%.15s",babb_class_name(i));
            out->dense_rows[i].value[0]=0;}}
        out->n_dense=6;
        snprintf(out->rows[0].label,16,"TOKEN");snprintf(out->rows[0].value,16,"punched");
        out->rows[0].sym=-1;out->n_rows=1;
        snprintf(out->hint,36,"both back");break;
    case UI_FACE_GESTURES:
        L(out,0,"L work");L(out,1,"L2 learn");
        L(out,2,"R pause");
        snprintf(out->hint,36,"both menu/back");break;
    case UI_FACE_ADD_ENTRY:
        out->token=ctx->entry_reported?UI_TOKEN_REPORTED:UI_TOKEN_PLANNED;
        snprintf(out->token_label,16,"%s",
                 ctx->entry_reported?"REPORTED":"PLANNED");
        out->icon=ctx->entry_reported?IC_REPORTED:IC_PLANNED;
        Lf(out,0,"STEP %s",ctx->entry_step?ctx->entry_step:"KIND");
        if(!out->has_list){ /* confirm face */
            snprintf(out->lines[1],32,"%s %.10s",
                ctx->selected_cls>=0?babb_class_name(ctx->selected_cls):"WORK",
                ctx->selected_code?ctx->selected_code:"NO CODE");
            Lf(out,2,"AT %s",ctx->entry_when?ctx->entry_when:"--");
            /* length/note ride hint-safe lines via rows below */
            snprintf(out->hint,36,"%s",ctx->entry_note&&ctx->entry_note[0]
                ?"both back only":"Rh save both back");
            if(ctx->entry_note&&ctx->entry_note[0])
                snprintf(out->lines[0],32,"%.31s",ctx->entry_note);
            else if(ctx->entry_len)
                snprintf(out->lines[0],32,"LEN %.20s",ctx->entry_len);
        } else snprintf(out->hint,36,"R/L move Rh pick");
        break;
    default: break;
    }

    /* Budget derivation (audit): compact non-empty lines into
     * rows; big faces <=2 rows, plain <=3; label<=10 value<=9 so
     * label+value fit font2 across 120px; hint complete <=20,
     * never truncated mid-word (fail-safe whole hint). */
    {int i,maxrows=out->big[0]?2:UI_ROWS;
     for(i=0;i<UI_LINES&&out->n_rows<(unsigned)maxrows;i++){
        char *sp; if(!out->lines[i][0])continue;
        sp=strrchr(out->lines[i],' ');
        if(sp&&sp!=out->lines[i]&&(sp-out->lines[i])<=10&&strlen(sp+1)<=9){
            snprintf(out->rows[out->n_rows].label,16,"%.*s",(int)(sp-out->lines[i]),out->lines[i]);
            snprintf(out->rows[out->n_rows].value,16,"%.15s",sp+1);}
        else snprintf(out->rows[out->n_rows].label,16,"%.15s",out->lines[i]);
        out->rows[out->n_rows].sym=-1; out->n_rows++;}
     for(i=UI_ROWS;i<UI_LINES;i++)out->lines[i][0]=0;
     if(strlen(out->hint)>UI_HINT_MAX)
        snprintf(out->hint,sizeof out->hint,"Rh pick both back");
     if(face==UI_FACE_HOME_TODAY||face==UI_FACE_TOTALS_TODAY||face==UI_FACE_MASTER_ALL||face==UI_FACE_MASTER_WEEK||face==UI_FACE_MASTER_MONTH){
        if(face==UI_FACE_HOME_TODAY&&ctx->now_wall_epoch_min){
            uint64_t bc[BABB_CLASS_COUNT];
            ui_totals_window(c,ctx->eval_tick,0,ctx->now_wall_epoch_min,ctx->tz_offset_min,bc,0);
            for(i=0;i<6;i++)t.by_class_ms[i]=bc[i];
            t.work_incl_related_ms=bc[BABB_WORK]+bc[BABB_RELATED];}
        out->dense=1;
        for(i=0;i<6;i++){fmt_min(t.by_class_ms[i],b1,sizeof b1);
            out->dense_rows[i].sym=i; out->dense_rows[i].token=UI_TOKEN_PUNCHED;
            snprintf(out->dense_rows[i].label,16,"%.15s",ctx->selected_code?ctx->selected_code:"--");
            snprintf(out->dense_rows[i].value,16,"%.15s",b1);}
        out->n_dense=6;
        fmt_min(t.work_incl_related_ms,b1,sizeof b1);
        snprintf(out->rows[0].label,16,"WORK+REL");snprintf(out->rows[0].value,16,"%.15s",b1);
        out->rows[0].sym=-1; out->n_rows=1;
        if(face!=UI_FACE_HOME_TODAY)
            snprintf(out->hint,sizeof out->hint,"held separate");
        else if(out->has_list)
            snprintf(out->hint,sizeof out->hint,"Rh fix both back");}}
    /* Token-row geometry: label at x22, right text (status else
     * breadcrumb) right-aligned x124, font1 = 6px/char. If they
     * would meet, the label yields -- token shape still carries
     * provenance (RUNRUN overlap, owner 2026-12-29). */
    {const char*right=out->status[0]?out->status:out->path;
     if(out->token_label[0]&&right[0]&&
        22+6*(int)strlen(out->token_label)>
        124-6*(int)strlen(right))
        out->token_label[0]=0;}
}
