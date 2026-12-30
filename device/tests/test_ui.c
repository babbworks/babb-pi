#include <stdio.h>
#include <string.h>
#include "../port/ui.h"
#include "../port/app.h"
static int checks,fails;
#define CHECK(x) do{checks++;if(!(x)){fails++;printf("FAIL %s line %d\n",#x,__LINE__);}}while(0)
static int stub_ok(void*c,uint32_t s,uint64_t t,uint32_t b){(void)c;(void)s;(void)t;(void)b;return 0;}
static int mark_ok(void*c,const babb_mark*m){(void)c;(void)m;return 0;}
int main(void){
    babb_core core; babb_storage st={0,stub_ok,mark_ok};
    babb_init(&core,1,st);
    ui_context ctx; memset(&ctx,0,sizeof ctx);
    ctx.journal_ok=1;ctx.anchored=1;ctx.date_str="TUE 29 DEC";
    ctx.time_str="19:08";ctx.eval_tick=3600000;ctx.selected_cls=BABB_WORK;
    ctx.selected_code="G-07";ctx.punch_no=7;ctx.last_punch="WORK 18:31";
    /* all 45 faces build, NOW + SELECTED + bold state present */
    {int f;for(f=1;f<=45;f++){ui_model m;ui_build((ui_face)f,&core,&ctx,0,&m);
        CHECK(m.face==(ui_face)f);CHECK(strstr(m.now,"NOW"));
        CHECK(strstr(m.selected,"SELECTED"));CHECK(m.state[0]);
        CHECK(ui_icon_name(m.icon)[0]);}}
    {ui_model m;ui_build(UI_FACE_HOME_TODAY,&core,&ctx,0,&m);
     CHECK(strstr(m.now,"19:08"));CHECK(!strcmp(m.state,"TODAY"));}
    {ui_context c2=ctx;c2.anchored=0;c2.time_str=0;ui_model m;
     ui_build(UI_FACE_HOME_NO_CLOCK,&core,&c2,0,&m);
     CHECK(strstr(m.now,"--:--"));CHECK(!strcmp(m.state,"NO CLOCK"));}
    /* list grammar */
    {ui_list l;static const char*it[]={"a","b","c"};ui_list_init(&l,it,3);
     ui_list_gesture(&l,G_R1);CHECK(l.cursor==1);
     ui_list_gesture(&l,G_L1);CHECK(l.cursor==0);
     ui_list_gesture(&l,G_L1);CHECK(l.cursor==2);
     ui_list_gesture(&l,G_RHOLD);CHECK(l.result==UI_LIST_PICKED);}
    {ui_list l;static const char*it[]={"a"};ui_list_init(&l,it,1);
     ui_list_gesture(&l,G_LHOLD);CHECK(l.result==UI_LIST_LEFT);}
    /* rest/break counters */
    {ui_context c2=ctx;c2.rest_elapsed_ms=12*60000;c2.rest_set_min=15;
     ui_model m;ui_build(UI_FACE_BREAK,&core,&c2,0,&m);
     CHECK(strstr(m.lines[0],"SET "));CHECK(!strstr(m.lines[0],"SET FOR"));CHECK(strstr(m.lines[1],"LEFT"));
     c2.rest_elapsed_ms=18*60000;ui_build(UI_FACE_BREAK_OVER,&core,&c2,0,&m);
     CHECK(strstr(m.lines[1],"OVER +"));}
    /* punch + facet, code list recent-first, totals */
    {babb_app a;app_init(&a,&core);gesture g;memset(&g,0,sizeof g);
     g.kind=G_L1;g.tick_occ=0;g.tick_commit=0;app_gesture(&a,&g);
     CHECK(a.running!=0);
     g.kind=G_BOTH1;g.tick_occ=1000;app_gesture(&a,&g);
     CHECK(a.mode==APP_CODE_LIST);
     /* pick G-07: navigate to it */
     {unsigned i;for(i=0;i<a.list.n;i++)if(!strcmp(a.list.items[i],"G-07"))break;
      CHECK(i<a.list.n);a.list.cursor=i;}
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_NORMAL);CHECK(!strcmp(a.selected_code,"G-07"));
     {char items[16][UI_ITEM_LEN];static const char*cp[]={"01","G-07"};
      unsigned n=ui_code_list(&core,cp,2,items,16);
      CHECK(!strcmp(items[0],"-- none --"));
      CHECK(!strcmp(items[1],"G-07"));CHECK(!strcmp(items[n-1],"new..."));}
     {ui_total_row rows[8];unsigned nr=ui_totals_by_code(&core,3600000,rows,8);
      CHECK(nr>=1);CHECK(!strcmp(rows[0].key,"G-07"));}
     {ui_total_row rows[8];unsigned nr=ui_totals_combo(&core,3600000,rows,8);
      CHECK(nr>=1);CHECK(strstr(rows[0].key,"WORK"));}
     /* menu + totals + day close */
     babb_tray_close(&core);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_MENU);
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_TOTALS);
     g.kind=G_LHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_NORMAL);
     g.kind=G_BOTH_HOLD;app_gesture(&a,&g);CHECK(a.mode==APP_DAY_CLOSE);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_LOCKED&&a.day_closed);
     CHECK(app_current_face(&a,1,0)==UI_FACE_DAY_CLOSED);
     CHECK(app_current_face(&a,0,0)==UI_FACE_NO_LOG);}
    /* sleep wake consumed */
    {babb_app a;app_init(&a,&core);a.mode=APP_SLEEP;a.sleeping=1;
     gesture g;memset(&g,0,sizeof g);g.kind=G_L1;app_gesture(&a,&g);
     CHECK(a.mode==APP_NORMAL&&!a.running);}
    /* bonjour stub labelled */
    {ui_model m;ui_build(UI_FACE_NEARBY_LOOKING,&core,&ctx,0,&m);
     CHECK(m.bonjour_stub);CHECK(strstr(m.lines[2],"view only"));}
    {ui_model m;int f;for(f=1;f<=45;f++){ui_build((ui_face)f,&core,&ctx,0,&m);
        CHECK(m.n_rows<=3);CHECK(strlen(m.hint)<=20);CHECK(strlen(m.state)<=8);
        CHECK(m.header_time[0]);CHECK(!m.lines[3][0]);}
    ui_build(UI_FACE_HOME_TODAY,&core,&ctx,0,&m);
    CHECK(m.dense&&m.n_dense==6);CHECK(m.dense_rows[0].sym==0);
    CHECK(m.dense_rows[1].sym==1);CHECK(m.token==UI_TOKEN_PUNCHED);
    CHECK(SYM_LEARN[1]!=SYM_TEACH[1]); /* wedges opposite, no tray */
    CHECK(ICON_MENU[1]&&ICON_DAY_CLOSE[5]);}
    /* audit 2026-12-29: geometry/width/hint budget, all faces */
    {ui_model m;int f;for(f=1;f<=45;f++){unsigned i;
        ui_build((ui_face)f,&core,&ctx,0,&m);
        CHECK(strlen(m.hint)<=20);
        CHECK(strcmp(m.hint+strlen(m.hint)-2,"ho")!=0||!strstr(m.hint,"R-ho"));
        CHECK(m.n_rows<=(m.big[0]?2u:3u));
        CHECK(strlen(m.header_time)<=5);
        for(i=0;i<m.n_rows;i++){CHECK(strlen(m.rows[i].label)<=10);
            CHECK(strlen(m.rows[i].value)<=9);}
        for(i=0;i<m.n_dense;i++){CHECK(strlen(m.dense_rows[i].label)<=15);
            CHECK(strlen(m.dense_rows[i].value)<=9);}
        if(m.has_list)for(i=0;i<m.list.n;i++)
            CHECK(strlen(m.list.items[i])<=15);
        CHECK(m.icon>=0&&m.icon<IC_COUNT);}}
    {ui_model m;ui_build(UI_FACE_COUNTING,&core,&ctx,0,&m);
     CHECK(strstr(m.status,"RUN x"));CHECK(!strstr(m.rows[0].label,"RUNNING"));
     ui_build(UI_FACE_MENU,&core,&ctx,0,&m);
     CHECK(m.list.icons[0]==IC_TOTALS&&m.list.icons[3]==IC_DAY_CLOSE);}
    /* wired faces: menu totals pick + codes read reach faces */
    {babb_app a;app_init(&a,&core);gesture g;memset(&g,0,sizeof g);
     babb_tray_close(&core);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_MENU);
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_TOTALS);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_FACE&&app_current_face(&a,1,0)==UI_FACE_TOTALS_TODAY);
     g.kind=G_LHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_NORMAL);}
    printf("ui: %d checks, %d failures\n",checks,fails);
    return fails?1:0;
}
