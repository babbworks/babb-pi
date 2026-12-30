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
    {int f;for(f=1;f<=51;f++){ui_model m;ui_build((ui_face)f,&core,&ctx,0,&m);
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
     CHECK(a.mode==APP_MENU&&!strcmp(a.list.items[a.list.cursor],"CODE"));
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_CODE_LIST);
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
     a.list.cursor=1;g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_TOTALS);
     g.kind=G_BOTH1;app_gesture(&a,&g);
     CHECK(a.mode==APP_MENU&&a.list.cursor==1); /* back one layer */
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_NORMAL);
     g.kind=G_BOTH_HOLD;app_gesture(&a,&g);CHECK(a.mode==APP_DAY_CLOSE);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_LOCKED&&a.day_closed);
     CHECK(app_current_face(&a,1,0)==UI_FACE_DAY_CLOSED);
     CHECK(app_current_face(&a,0,0)==UI_FACE_NO_LOG);}
    /* sleep wake consumed */
    {babb_app a;app_init(&a,&core);a.mode=APP_SLEEP;a.sleeping=1;
     gesture g;memset(&g,0,sizeof g);g.kind=G_L1;g.tick_commit=1000;
     app_gesture(&a,&g);
     CHECK(a.mode==APP_WAKE&&!a.running); /* wake face, press consumed */
     CHECK(app_tick(&a,2600)==1&&a.mode==APP_NORMAL);}
    /* bonjour stub labelled */
    {ui_model m;ui_build(UI_FACE_NEARBY_LOOKING,&core,&ctx,0,&m);
     CHECK(m.bonjour_stub);CHECK(strstr(m.lines[2],"view only"));}
    {ui_model m;int f;for(f=1;f<=51;f++){ui_build((ui_face)f,&core,&ctx,0,&m);
        CHECK(m.n_rows<=3);CHECK(strlen(m.hint)<=20);CHECK(strlen(m.state)<=8);
        CHECK(m.header_time[0]);CHECK(!m.lines[3][0]);}
    ui_build(UI_FACE_HOME_TODAY,&core,&ctx,0,&m);
    CHECK(m.dense&&m.n_dense==6);CHECK(m.dense_rows[0].sym==0);
    CHECK(m.dense_rows[1].sym==1);CHECK(m.token==UI_TOKEN_PUNCHED);
    CHECK(SYM_LEARN[1]!=SYM_TEACH[1]); /* wedges opposite, no tray */
    CHECK(ICON_MENU[1]&&ICON_DAY_CLOSE[5]);}
    /* audit 2026-12-29: geometry/width/hint budget, all faces */
    {ui_model m;int f;for(f=1;f<=51;f++){unsigned i;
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
     CHECK(m.list.icons[0]==IC_LAP&&m.list.icons[1]==IC_TOTALS&&m.list.icons[6]==IC_DAY_CLOSE);
     CHECK(!strcmp(m.list.items[0],"TODAY")&&!strcmp(m.list.items[3],"ADD REPORTED")&&!strcmp(m.list.items[4],"ADD PLANNED")&&!strcmp(m.list.items[7],"HELP"));}
    /* wired faces: menu totals pick + codes read reach faces */
    {babb_app a;app_init(&a,&core);gesture g;memset(&g,0,sizeof g);
     babb_tray_close(&core);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_MENU);
     a.list.cursor=1;g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_TOTALS);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_FACE&&app_current_face(&a,1,0)==UI_FACE_TOTALS_TODAY);
     CHECK(!strcmp(app_nav_path(&a),"TOTALS>VIEW"));
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_TOTALS);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_MENU);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_NORMAL);}
    /* fuller system pass: lap transient, tag countdown, held
     * offers, rest span, history correction, totals paths */
    {babb_core c2; babb_init(&c2,7,st); babb_app a; app_init(&a,&c2);
     gesture g; memset(&g,0,sizeof g);
     g.kind=G_L1;g.tick_occ=0;g.tick_commit=0;app_gesture(&a,&g);
     CHECK(a.mode==APP_TAG_WAIT);
     CHECK(app_current_face(&a,1,0)==UI_FACE_TAG_WAITING);
     {ui_context x;char db[24],tb[16];
      app_ui_context(&a,10000,1,0,&x,db,tb);
      CHECK(x.tag_wait_left_ms==20000);}
     CHECK(app_tick(&a,30000)==1&&a.mode==APP_NORMAL&&!c2.tray_seq);
     /* lap transient then tag wait; punch never gated */
     g.kind=G_L1;g.tick_occ=60000;g.tick_commit=60400;app_gesture(&a,&g);
     CHECK(a.mode==APP_LAP&&app_current_face(&a,1,0)==UI_FACE_LAP);
     CHECK(app_tick(&a,62000)==1&&a.mode==APP_TAG_WAIT);
     /* code pick after punch */
     g.kind=G_BOTH1;g.tick_occ=63000;app_gesture(&a,&g);
     CHECK(a.mode==APP_MENU&&!strcmp(a.list.items[a.list.cursor],"CODE"));
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_CODE_LIST);
     {unsigned i;for(i=0;i<a.list.n;i++)if(!strcmp(a.list.items[i],"BB-12"))break;
      a.list.cursor=i;}
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_NORMAL&&!strcmp(a.selected_code,"BB-12"));
     /* held disposition offers: end held, reported */
     g.kind=G_R1;g.tick_occ=120000;g.tick_commit=120400;app_gesture(&a,&g);
     CHECK(a.suspended&&!a.running);
     babb_tray_close(&c2);
     g.kind=G_BOTH1;g.tick_occ=121000;app_gesture(&a,&g);
     CHECK(a.mode==APP_MENU&&!strcmp(a.list.items[0],"HELD"));
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_HELD_OFFER);
     a.list.cursor=1; /* END HELD */
     g.kind=G_RHOLD;g.tick_occ=122000;g.tick_commit=122400;app_gesture(&a,&g);
     CHECK(!a.suspended&&c2.marks[c2.n_marks-1].phase==BABB_DISPOSITION);
     CHECK(c2.marks[c2.n_marks-1].stratum==BABB_REPORTED);
     /* rest span selection, occurrence latched */
     g.kind=G_RHOLD;g.tick_occ=180000;g.tick_commit=180600;app_gesture(&a,&g);
     g.kind=G_R1;g.tick_occ=181000;app_gesture(&a,&g);
     CHECK(a.mode==APP_REST_SPAN&&a.list.cursor==4);
     a.list.cursor=2; /* 15 MIN */
     g.kind=G_RHOLD;g.tick_occ=182000;g.tick_commit=182400;app_gesture(&a,&g);
     CHECK(a.running_cls==BABB_REST&&c2.marks[c2.n_marks-1].provided_min==15);
     CHECK(c2.marks[c2.n_marks-1].tick_occ==180000);
     CHECK(app_current_face(&a,1,0)==UI_FACE_REST);
     {ui_context x;char db[24],tb[16];
      app_ui_context(&a,240000,1,0,&x,db,tb);
      CHECK(x.rest_set_min==15&&x.rest_elapsed_ms==60000);}
     /* history -> correction supersedes code in totals */
     babb_tray_close(&c2);
     g.kind=G_BOTH1;g.tick_occ=300000;app_gesture(&a,&g);
     CHECK(a.mode==APP_MENU);
     a.list.cursor=0; /* TODAY */
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_HISTORY&&a.hist_n>=3);
     CHECK(app_current_face(&a,1,0)==UI_FACE_HOME_TODAY);
     /* pick the BB-12 work row (recent-first: rest, work, work) */
     {unsigned i;for(i=0;i<a.list.n;i++)
        if(strstr(a.list.items[i],"BB-12"))break;
      CHECK(i<a.list.n);a.list.cursor=i;}
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_CORRECT);
     {unsigned i;for(i=0;i<a.list.n;i++)if(!strcmp(a.list.items[i],"G-07"))break;
      CHECK(i<a.list.n);a.list.cursor=i;}
     g.kind=G_RHOLD;g.tick_occ=301000;g.tick_commit=301400;app_gesture(&a,&g);
     CHECK(a.mode==APP_NORMAL);
     CHECK(c2.marks[c2.n_marks-1].phase==BABB_FACET);
     CHECK(c2.marks[c2.n_marks-1].stratum==BABB_REPORTED);
     {ui_total_row rows[8];unsigned nr=ui_totals_by_code(&c2,360000,rows,8),i;
      int saw_g=0,saw_bb=0;
      for(i=0;i<nr;i++){if(!strcmp(rows[i].key,"G-07"))saw_g=1;
                        if(!strcmp(rows[i].key,"BB-12"))saw_bb=1;}
      CHECK(saw_g&&!saw_bb); /* correction superseded */}
     {ui_total_row rows[8];unsigned nr=ui_totals_by_tag(&c2,360000,rows,8),i;
      int saw_g=0,saw_notag=0;
      for(i=0;i<nr;i++){if(!strcmp(rows[i].key,"G-07"))saw_g=1;
                        if(!strcmp(rows[i].key,"NO TAG"))saw_notag=1;}
      CHECK(saw_g&&saw_notag);}
     /* totals menu paths: BY CODE / BY TAG / COMBO */
     {static const ui_face want[]={UI_FACE_TOTALS_CODE,UI_FACE_TOTALS_TAG,
        UI_FACE_TOTALS_COMBO};int k;
      for(k=0;k<3;k++){
        g.kind=G_BOTH1;g.tick_occ=310000+k;app_gesture(&a,&g);
        CHECK(a.mode==APP_MENU);
        a.list.cursor=1;g.kind=G_RHOLD;app_gesture(&a,&g);
        CHECK(a.mode==APP_TOTALS&&a.list.n==7);
        a.list.cursor=(unsigned)(k+1);g.kind=G_RHOLD;app_gesture(&a,&g);
        CHECK(a.mode==APP_FACE&&app_current_face(&a,1,0)==want[k]);
        g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_TOTALS);
        g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_MENU);
        g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_NORMAL);}}}

    /* navigation pass: layers, back stack, legend, no dead ends */
    {babb_core c3;babb_init(&c3,9,st);babb_app a;app_init(&a,&c3);
     gesture g;memset(&g,0,sizeof g);g.tick_occ=1000;g.tick_commit=1000;
     /* first use: start -> legend -> back home */
     a.mode=APP_START;g.kind=G_BOTH_HOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_FACE&&app_current_face(&a,1,0)==UI_FACE_LEGEND);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_NORMAL);
     /* menu layers in order */
     g.kind=G_BOTH1;app_gesture(&a,&g);
     CHECK(a.mode==APP_MENU&&a.list.n==8);
     CHECK(!strcmp(a.list.items[0],"TODAY")&&!strcmp(a.list.items[1],"TOTALS")
        &&!strcmp(a.list.items[2],"CODE")&&!strcmp(a.list.items[3],"ADD REPORTED")
        &&!strcmp(a.list.items[4],"ADD PLANNED")&&!strcmp(a.list.items[5],"NEARBY")
        &&!strcmp(a.list.items[6],"DAY")&&!strcmp(a.list.items[7],"HELP"));
     CHECK(!strcmp(app_nav_path(&a),"HOME>MENU"));
     /* HELP -> LEGEND/GESTURES/CODES, back each time */
     a.list.cursor=7;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_HELP&&a.list.n==3);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(app_current_face(&a,1,0)==UI_FACE_LEGEND);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_HELP);
     a.list.cursor=1;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(app_current_face(&a,1,0)==UI_FACE_GESTURES);
     g.kind=G_LHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_HELP);
     g.kind=G_BOTH1;app_gesture(&a,&g);
     CHECK(a.mode==APP_MENU&&a.list.cursor==7);
     /* DAY layer */
     a.list.cursor=6;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_DAY&&a.list.n==5);
     a.list.cursor=2;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(app_current_face(&a,1,0)==UI_FACE_CLOCK_SET);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_DAY);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_MENU);
     /* NEARBY one back to list */
     {bonjour_peer peer;memset(&peer,0,sizeof peer);
      strcpy(peer.code,"G-07");strcpy(peer.place,"yard");
      peer.offers=BONJOUR_OFFER_HELLO|BONJOUR_OFFER_CLOCK;peer.used=1;
      CHECK(bonjour_seen(&a.bj,&peer,1000)==0);}
     a.list.cursor=5;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_NEARBY&&!strcmp(a.list.items[0],"G-07 yard"));
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(app_current_face(&a,1,0)==UI_FACE_NEARBY_ONE);
     g.kind=G_RHOLD;app_gesture(&a,&g); /* ask hello */
     CHECK(a.bj.state==BJ_WAITING);
     CHECK(app_current_face(&a,1,0)==UI_FACE_NEARBY_WAITING);
     bonjour_ask_result(&a.bj,1,60,2000);
     CHECK(a.bj.state==BJ_GRANTED&&a.bj.grant_min==60);
     CHECK(bonjour_tick(&a.bj,2000+61*60000)==1);
     CHECK(a.bj.state==BJ_LOOKING); /* grant ended, scoped */
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_NEARBY);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_MENU);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_NORMAL);
     /* punch gestures inert in menu: no accidental marks */
     {size_t nm=c3.n_marks;
      g.kind=G_BOTH1;app_gesture(&a,&g);
      g.kind=G_L2;app_gesture(&a,&g);g.kind=G_R2;app_gesture(&a,&g);
      CHECK(c3.n_marks==nm&&a.mode==APP_MENU);
      g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_NORMAL);}
     /* fault face: no invisible punching */
     a.journal_ok=0;g.kind=G_L1;app_gesture(&a,&g);
     CHECK(!a.running&&a.mode==APP_NORMAL);a.journal_ok=1;
     /* no dead ends: both-single from every nav mode reaches
      * NORMAL in <=4 steps (START/LOCKED/SLEEP intentional) */
     {static const app_mode modes[]={APP_MENU,APP_TOTALS,APP_NEARBY,
        APP_DAY,APP_HELP,APP_HISTORY,APP_CODE_LIST,APP_CORRECT,
        APP_HELD_OFFER,APP_REST_SPAN,APP_FACE,APP_DAY_CLOSE,
        APP_REST_SELECT,APP_ADD_KIND,APP_ADD_CODE,APP_ADD_DAY,
        APP_ADD_HOUR,APP_ADD_MIN,APP_ADD_LEN,APP_ADD_CONFIRM};
      unsigned mi;for(mi=0;mi<sizeof modes/sizeof modes[0];mi++){
        int steps=0;
        a.mode=APP_NORMAL;g.kind=G_BOTH1;app_gesture(&a,&g);
        /* enter target via menu where possible, else direct */
        a.mode=modes[mi];
        if(modes[mi]==APP_TOTALS){a.nav_parent=APP_MENU;a.nav_cursor=1;}
        else if(modes[mi]==APP_DAY||modes[mi]==APP_HELP
             ||modes[mi]==APP_NEARBY||modes[mi]==APP_HISTORY
             ||modes[mi]==APP_CODE_LIST){a.nav_parent=APP_MENU;a.nav_cursor=0;}
        else if(modes[mi]==APP_CORRECT){a.nav_parent=APP_HISTORY;a.nav_cursor=0;}
        else if(modes[mi]==APP_ADD_KIND){a.nav_parent=APP_MENU;a.nav_cursor=3;}
        else if(modes[mi]==APP_ADD_CODE){a.nav_parent=APP_ADD_KIND;a.nav_cursor=0;}
        else if(modes[mi]==APP_ADD_DAY){a.nav_parent=APP_ADD_CODE;a.nav_cursor=0;}
        else if(modes[mi]==APP_ADD_HOUR){a.nav_parent=APP_ADD_DAY;a.nav_cursor=0;}
        else if(modes[mi]==APP_ADD_MIN){a.nav_parent=APP_ADD_HOUR;a.nav_cursor=0;}
        else if(modes[mi]==APP_ADD_LEN){a.nav_parent=APP_ADD_MIN;a.nav_cursor=0;}
        else if(modes[mi]==APP_ADD_CONFIRM){a.nav_parent=APP_ADD_LEN;a.nav_cursor=0;}
        else{a.nav_parent=APP_NORMAL;a.nav_cursor=0;}
        if(modes[mi]==APP_FACE)a.face_view=UI_FACE_LEGEND;
        while(a.mode!=APP_NORMAL&&steps<9){
            g.kind=G_BOTH1;app_gesture(&a,&g);steps++;}
        CHECK(a.mode==APP_NORMAL);}}
    }
    /* RUNRUN overlap: token label never meets status/path */
    {ui_model m;int f;for(f=1;f<=51;f++){const char*right;
        ui_build((ui_face)f,&core,&ctx,0,&m);
        right=m.status[0]?m.status:m.path;
        CHECK(!m.token_label[0]||!right[0]||
              22+6*(int)strlen(m.token_label)<=124-6*(int)strlen(right));}
     ui_build(UI_FACE_COUNTING,&core,&ctx,0,&m);
     CHECK(strstr(m.status,"RUN x"));CHECK(!m.token_label[0]);}
    /* entry depth: reported hollow counts, planned dashed doesn't */
    {babb_core c4;babb_init(&c4,11,st);babb_app a;app_init(&a,&c4);
     gesture g;memset(&g,0,sizeof g);
     /* anchor: local 2026-12-29 20:00 at tz -300 (epoch min UTC) */
     uint32_t wall=(uint32_t)((long)20819*1440+20*60+300);
     CHECK(app_usb_anchor(&a,0,0,wall,-300)!=0);
     g.tick_occ=60000;g.tick_commit=60000;
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_MENU);
     a.list.cursor=3;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_ADD_KIND&&a.add_reported);
     CHECK(app_current_face(&a,1,0)==UI_FACE_ADD_ENTRY);
     {ui_context x;char db[24],tb[16];ui_model m;
      app_ui_context(&a,60000,1,0,&x,db,tb);
      ui_build(UI_FACE_ADD_ENTRY,&c4,&x,&a.list,&m);
      CHECK(m.token==UI_TOKEN_REPORTED);CHECK(!strcmp(m.state,"REPORTED"));}
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_ADD_CODE);
     {unsigned i;for(i=0;i<a.list.n;i++)if(!strcmp(a.list.items[i],"G-07"))break;
      CHECK(i<a.list.n);a.list.cursor=i;}
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_ADD_DAY);
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_ADD_HOUR);
     CHECK(a.add_hour==19); /* default an hour ago */
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_ADD_MIN);
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_ADD_LEN);
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_ADD_CONFIRM);
     CHECK(!a.add_note[0]);
     {size_t nm=c4.n_marks;
      g.kind=G_RHOLD;g.tick_occ=61000;g.tick_commit=61000;app_gesture(&a,&g);
      CHECK(a.mode==APP_NORMAL&&c4.n_marks==nm+1);
      CHECK(c4.marks[c4.n_marks-1].stratum==BABB_REPORTED);
      CHECK(c4.marks[c4.n_marks-1].provided_min==60);
      CHECK(!strcmp(c4.marks[c4.n_marks-1].assoc,"G-07"));
      CHECK(!a.running); /* reported span never runs */}
     {babb_totals t;babb_fold(&c4,120000,&t);
      CHECK(t.by_class_ms[BABB_WORK]==3600000); /* D-16 counts */
      CHECK(t.open_instances==0);}
     {ui_total_row rows[8];unsigned nr=ui_totals_by_code(&c4,120000,rows,8);
      CHECK(nr==1&&!strcmp(rows[0].key,"G-07")&&rows[0].ms==3600000);}
     /* planned: tomorrow default, dashed, does not count */
     g.kind=G_BOTH1;g.tick_occ=62000;app_gesture(&a,&g);
     a.list.cursor=4;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_ADD_KIND&&!a.add_reported);
     {ui_context x;char db[24],tb[16];ui_model m;
      app_ui_context(&a,62000,1,0,&x,db,tb);
      ui_build(UI_FACE_ADD_ENTRY,&c4,&x,&a.list,&m);
      CHECK(m.token==UI_TOKEN_PLANNED);CHECK(!strcmp(m.state,"PLANNED"));}
     g.kind=G_RHOLD;app_gesture(&a,&g); /* kind */
     a.list.cursor=0;g.kind=G_RHOLD;app_gesture(&a,&g); /* no code */
     CHECK(a.mode==APP_ADD_DAY);
     a.list.cursor=1;g.kind=G_RHOLD;app_gesture(&a,&g); /* tomorrow */
     CHECK(a.add_day_off==1);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_ADD_CONFIRM&&!a.add_note[0]);
     g.kind=G_RHOLD;g.tick_occ=63000;g.tick_commit=63000;app_gesture(&a,&g);
     CHECK(a.mode==APP_NORMAL);
     CHECK(c4.marks[c4.n_marks-1].stratum==BABB_PROJECTED);
     {babb_totals t;babb_fold(&c4,120000,&t);
      CHECK(t.by_class_ms[BABB_WORK]==3600000); /* plan adds nothing */}
     /* history shows both, token icons hollow/dashed */
     g.kind=G_BOTH1;app_gesture(&a,&g);
     a.list.cursor=0;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_HISTORY&&a.hist_n==2);
     CHECK(a.list.icons[0]==IC_PLANNED&&a.list.icons[1]==IC_REPORTED);
     /* reported in future refused at confirm */
     {babb_app a2;app_init(&a2,&c4);
      a2.wall_epoch_min=a.wall_epoch_min;a2.tz_offset_min=-300;
      a2.anchor_tick=0;a2.anchor_boot=c4.boot_id;
      g.kind=G_BOTH1;g.tick_occ=64000;app_gesture(&a2,&g);
      a2.list.cursor=3;g.kind=G_RHOLD;app_gesture(&a2,&g);
      g.kind=G_RHOLD;app_gesture(&a2,&g);
      a2.list.cursor=0;g.kind=G_RHOLD;app_gesture(&a2,&g);
      g.kind=G_RHOLD;app_gesture(&a2,&g); /* today */
      a2.list.cursor=23;g.kind=G_RHOLD;app_gesture(&a2,&g); /* 23:00 future */
      g.kind=G_RHOLD;app_gesture(&a2,&g);
      g.kind=G_RHOLD;app_gesture(&a2,&g);
      CHECK(a2.mode==APP_ADD_CONFIRM&&!strcmp(a2.add_note,"IN FUTURE"));
      {size_t nm=c4.n_marks;
       g.kind=G_RHOLD;app_gesture(&a2,&g);
       CHECK(a2.mode==APP_ADD_CONFIRM&&c4.n_marks==nm); /* refused */}
      g.kind=G_BOTH1;app_gesture(&a2,&g);CHECK(a2.mode==APP_ADD_LEN);}
     /* unanchored: CLOCK NOT SET, save refuses */
     {babb_core c5;babb_init(&c5,12,st);babb_app a3;app_init(&a3,&c5);
      g.kind=G_BOTH1;g.tick_occ=1000;app_gesture(&a3,&g);
      a3.list.cursor=3;g.kind=G_RHOLD;app_gesture(&a3,&g);
      g.kind=G_RHOLD;app_gesture(&a3,&g);
      a3.list.cursor=0;g.kind=G_RHOLD;app_gesture(&a3,&g);
      g.kind=G_RHOLD;app_gesture(&a3,&g);
      g.kind=G_RHOLD;app_gesture(&a3,&g);
      g.kind=G_RHOLD;app_gesture(&a3,&g);
      g.kind=G_RHOLD;app_gesture(&a3,&g);
      CHECK(a3.mode==APP_ADD_CONFIRM&&!strcmp(a3.add_note,"CLOCK NOT SET"));
      g.kind=G_RHOLD;app_gesture(&a3,&g);
      CHECK(a3.mode==APP_ADD_CONFIRM&&c5.n_marks==0);}}
    /* fullest expression: wheel, genesis, boot, clock, reopen,
     * export/archive, wall windows, bonjour payload */
    { /* digit wheel via CODE -> new... -> G-99 */
     babb_core c6;babb_init(&c6,13,st);babb_app a;app_init(&a,&c6);
     gesture g;memset(&g,0,sizeof g);g.tick_occ=1000;g.tick_commit=1000;
     g.kind=G_L1;app_gesture(&a,&g); /* punch, tray open */
     g.kind=G_BOTH1;app_gesture(&a,&g);
     a.list.cursor=2;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_CODE_LIST);
     a.list.cursor=a.list.n-1;CHECK(!strcmp(a.list.items[a.list.cursor],"new..."));
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(a.mode==APP_NEW_CODE);
     {int i;for(i=0;i<6;i++){g.kind=G_R1;app_gesture(&a,&g);}} /* A->G */
     g.kind=G_RHOLD;app_gesture(&a,&g);CHECK(!strcmp(a.wheel_code,"G"));
     CHECK(a.wheel_idx==26); /* spun to digits */
     {int i;for(i=0;i<10;i++){g.kind=G_R1;app_gesture(&a,&g);}} /* 0->- */
     g.kind=G_RHOLD;app_gesture(&a,&g);
     g.kind=G_L1;app_gesture(&a,&g); /* '-' back to '9' */
     g.kind=G_RHOLD;app_gesture(&a,&g);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     g.kind=G_BOTH1;app_gesture(&a,&g); /* done */
     CHECK(a.mode==APP_NORMAL&&!strcmp(a.selected_code,"G-99"));
     {int found=0;unsigned i;for(i=0;i<a.n_codes;i++)
        if(!strcmp(a.codes[i],a.selected_code))found=1;
      CHECK(found);} }
    { /* genesis ceremony + boot faces */
     babb_core c7;babb_init(&c7,14,st);babb_app a;app_init(&a,&c7);
     gesture g;memset(&g,0,sizeof g);g.tick_occ=500;g.tick_commit=500;
     app_boot(&a,0,0);CHECK(a.boot_face==UI_FACE_GENESIS);
     a.mode=APP_START;g.kind=G_BOTH_HOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_GENESIS);
     g.kind=G_L1;app_gesture(&a,&g);CHECK(c7.n_marks==0); /* no accident */
     g.kind=G_BOTH_HOLD;app_gesture(&a,&g);
     CHECK(c7.n_marks==1&&c7.marks[0].phase==BABB_SESSION);
     CHECK(c7.marks[0].provided_min==BABB_SESSION_GENESIS);
     CHECK(app_current_face(&a,1,0)==UI_FACE_LOG_MADE);
     CHECK(babb_genesis(&c7,600,600)!=0); /* birth once */
     app_boot(&a,0,0);CHECK(a.boot_face==UI_FACE_LEGEND);
     app_boot(&a,1,0);CHECK(a.boot_face==UI_FACE_ARCHIVED);
     app_boot(&a,0,1);CHECK(a.boot_face==UI_FACE_UPDATED);
     a.suspended=99;a.running=0;app_boot(&a,0,0);
     CHECK(a.boot_face==UI_FACE_POWER_BACK); }
    { /* clock-set action, close/reopen marks, export/archive */
     babb_core c8;babb_init(&c8,15,st);babb_app a;app_init(&a,&c8);
     gesture g;memset(&g,0,sizeof g);g.tick_occ=1000;g.tick_commit=1000;
     g.kind=G_BOTH1;app_gesture(&a,&g);
     a.list.cursor=6;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_DAY&&a.list.n==5);
     a.list.cursor=2;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.clock_requested&&app_current_face(&a,1,0)==UI_FACE_CLOCK_SET);
     {uint32_t wall=(uint32_t)((long)20819*1440+20*60+300);
      CHECK(app_usb_anchor(&a,2000,2000,wall,-300)!=0);
      CHECK(!a.clock_requested&&a.mode==APP_FACE);}
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_DAY);
     a.list.cursor=3;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_EXPORT);
     g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_EXPORT&&!a.archived); /* archive before export refused */
     app_export_done(&a);
     CHECK(a.export_done&&app_current_face(&a,1,0)==UI_FACE_ARCHIVED);
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_DAY);
     a.list.cursor=4;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_EXPORT);
     g.kind=G_RHOLD;g.tick_occ=3000;app_gesture(&a,&g);
     CHECK(a.archived&&c8.marks[c8.n_marks-1].phase==BABB_SESSION);
     CHECK(c8.marks[c8.n_marks-1].provided_min==BABB_SESSION_ARCHIVE);
     /* close then reopen: marks, never deletion */
     g.kind=G_BOTH1;app_gesture(&a,&g);CHECK(a.mode==APP_DAY);
     a.list.cursor=0;g.kind=G_RHOLD;app_gesture(&a,&g);
     CHECK(a.mode==APP_DAY_CLOSE);
     g.kind=G_RHOLD;g.tick_occ=4000;app_gesture(&a,&g);
     CHECK(a.mode==APP_LOCKED&&a.day_closed);
     CHECK(c8.marks[c8.n_marks-1].provided_min==BABB_SESSION_CLOSE);
     {size_t nm=c8.n_marks;
      g.kind=G_BOTH_HOLD;g.tick_occ=5000;app_gesture(&a,&g);
      CHECK(a.mode==APP_NORMAL&&!a.day_closed&&c8.n_marks==nm+1);
      CHECK(c8.marks[c8.n_marks-1].provided_min==BABB_SESSION_REOPEN);
      CHECK(c8.marks[c8.n_marks-1].stratum==BABB_REPORTED);} }
    { /* wall-window totals: today vs last week vs unplaced */
     babb_core c9;babb_init(&c9,16,st);babb_app a;app_init(&a,&c9);
     uint32_t wall=(uint32_t)((long)20819*1440+20*60+300); /* Tue local */
     app_usb_anchor(&a,0,0,wall,-300);
     /* reported 60m today 19:00 local */
     babb_entry_span(&c9,BABB_REPORTED,BABB_WORK,"G-07",
         wall-60,-300,60,1000,1000);
     /* reported 120m 8 days ago */
     babb_entry_span(&c9,BABB_REPORTED,BABB_WORK,"G-07",
         wall-8*1440,-300,120,2000,2000);
     {uint64_t bc[BABB_CLASS_COUNT],unp=0;
      ui_totals_window(&c9,3000,0,wall,-300,bc,&unp);
      CHECK(bc[BABB_WORK]==3600000);
      ui_totals_window(&c9,3000,1,wall,-300,bc,&unp);
      CHECK(bc[BABB_WORK]==3600000); /* last week excluded */
      ui_totals_window(&c9,3000,2,wall,-300,bc,&unp);
      CHECK(bc[BABB_WORK]==3600000); /* Jan 1 local: 8 days ago is December, excluded */
      ui_totals_window(&c9,3000,3,wall,-300,bc,&unp);
      CHECK(bc[BABB_WORK]==3*3600000);} }
    { /* bonjour payload round-trip + denial + stale fade */
     bonjour b;bonjour_init(&b,"BB-12","bench",BONJOUR_OFFER_HELLO);
     uint8_t buf[31];unsigned n=bonjour_encode(&b,buf,31);
     bonjour_peer peer;
     CHECK(n==BONJOUR_PAYLOAD_LEN);
     CHECK(bonjour_decode(buf,n,&peer)==0);
     CHECK(!strcmp(peer.code,"BB-12")&&!strcmp(peer.place,"bench"));
     buf[0]='X';CHECK(bonjour_decode(buf,n,&peer)!=0);
     bonjour_look(&b);
     memset(&peer,0,sizeof peer);strcpy(peer.code,"G-07");
     strcpy(peer.place,"yard");peer.offers=BONJOUR_OFFER_CLOCK;peer.used=1;
     CHECK(bonjour_seen(&b,&peer,1000)==0);
     CHECK(bonjour_ask(&b,0,BONJOUR_OFFER_LOG)!=0); /* not offered */
     CHECK(bonjour_ask(&b,0,BONJOUR_OFFER_CLOCK)==0);
     bonjour_ask_result(&b,0,0,2000);
     CHECK(b.state==BJ_DENIED); /* silence/denial never yes */
     CHECK(bonjour_tick(&b,1000+121000)==1&&!b.peers[0].used); }
    { /* incoming bonjour ask surfaces, grant scoped */
     babb_core c10;babb_init(&c10,17,st);babb_app a;app_init(&a,&c10);
     bonjour_peer peer;memset(&peer,0,sizeof peer);
     strcpy(peer.code,"G-07");strcpy(peer.place,"yard");
     peer.offers=BONJOUR_OFFER_HELLO;peer.used=1;
     bonjour_look(&a.bj);bonjour_seen(&a.bj,&peer,1000);
     bonjour_incoming_ask(&a.bj,0,BONJOUR_OFFER_HELLO);
     CHECK(app_tick(&a,2000)==1);
     CHECK(app_current_face(&a,1,0)==UI_FACE_NEARBY_ASKED);
     gesture g;memset(&g,0,sizeof g);g.kind=G_RHOLD;g.tick_occ=3000;
     app_gesture(&a,&g);
     CHECK(a.bj.state==BJ_GRANTED);
     CHECK(app_current_face(&a,1,0)==UI_FACE_NEARBY_GRANTED); }
    printf("ui: %d checks, %d failures\n",checks,fails);
    return fails?1:0;
}
