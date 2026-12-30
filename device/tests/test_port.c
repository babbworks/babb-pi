#include "../core/babb.h"
#include "../port/gesture.h"
#include "../port/view.h"
#include "../port/app.h"
#include "../port/storage_file.h"
#include <stdio.h>
#include <string.h>
static int fails,checks;
#define CHECK(c) do{checks++; if(!(c)){fails++; printf("FAIL %d %s\n",__LINE__,#c);}}while(0)
static gesture press(gesture_classifier *g,int btn,uint64_t t,int dbl){
    gesture out; out.kind=G_NONE; out.tick_occ=0; out.tick_commit=0;
    gesture_edge(g,btn,1,t); gesture_edge(g,btn,0,t+80);
    if(dbl){ gesture_edge(g,btn,1,t+200); gesture_edge(g,btn,0,t+280); }
    gesture_poll(g,t+1000,&out); return out; }
int main(void){
    gesture_classifier g; gesture o; babb_core c; babb_app a; babb_view v;
    storage_file sf; babb_storage st;
    /* gestures: single occ latched at press, commit later */
    gesture_init(&g); o=press(&g,0,1000,0);
    CHECK(o.kind==G_L1 && o.tick_occ==1000 && o.tick_commit>o.tick_occ);
    gesture_init(&g); o=press(&g,0,1000,1); CHECK(o.kind==G_L2&&o.tick_occ==1000);
    gesture_init(&g); o=press(&g,1,1000,1); CHECK(o.kind==G_R2);
    gesture_init(&g); gesture_edge(&g,0,1,1000);
    CHECK(gesture_poll(&g,1600,&o)&&o.kind==G_LHOLD&&o.tick_occ==1000);
    gesture_init(&g); gesture_edge(&g,1,1,1000);
    CHECK(gesture_poll(&g,1600,&o)&&o.kind==G_RHOLD);
    gesture_init(&g); gesture_edge(&g,0,1,1000); gesture_edge(&g,1,1,1040);
    gesture_edge(&g,0,0,1200); gesture_edge(&g,1,0,1210);
    CHECK(gesture_poll(&g,1300,&o)&&o.kind==G_BOTH1&&o.tick_occ==1000);
    gesture_init(&g); gesture_edge(&g,0,1,1000); gesture_edge(&g,1,1,1040);
    CHECK(gesture_poll(&g,1700,&o)&&o.kind==G_BOTH_HOLD);
    /* debounce: bounce ignored */
    gesture_init(&g); gesture_edge(&g,0,1,1000); gesture_edge(&g,0,0,1005);
    gesture_edge(&g,0,1,1010); gesture_edge(&g,0,0,1200);
    CHECK(gesture_poll(&g,2000,&o)&&o.kind==G_L1&&o.tick_occ==1000);
    /* app mapping B + suspension + rest/break + lock */
    st=storage_file_open(&sf,"/tmp/babb-test-journal.log");
    babb_init(&c,7,st); app_init(&a,&c);
    o.kind=G_L1;o.tick_occ=0;o.tick_commit=400; app_gesture(&a,&o);
    CHECK(a.running&&a.running_cls==BABB_WORK);
    o.kind=G_L1;o.tick_occ=60000;o.tick_commit=60400; app_gesture(&a,&o); /* lap */
    CHECK(c.n_marks==2&&c.marks[1].phase==BABB_LAP); /* D-35 composite */
    o.kind=G_R1;o.tick_occ=120000;o.tick_commit=120400; app_gesture(&a,&o);
    CHECK(a.suspended&&!a.running);
    o.kind=G_L2;o.tick_occ=180000;o.tick_commit=180400; app_gesture(&a,&o);
    CHECK(a.running&&a.suspended); /* new instance while suspended D-25 */
    o.kind=G_RHOLD;o.tick_occ=240000;o.tick_commit=240600; app_gesture(&a,&o);
    CHECK(a.mode==APP_REST_SELECT);
    o.kind=G_R1;o.tick_occ=241000;o.tick_commit=241400; app_gesture(&a,&o);
    CHECK(a.mode==APP_REST_SPAN); /* span selection (D-27) */
    o.kind=G_RHOLD;o.tick_occ=242000;o.tick_commit=242400; app_gesture(&a,&o);
    CHECK(a.running_cls==BABB_REST&&c.marks[c.n_marks-1].sanctioned==1);
    CHECK(c.marks[c.n_marks-1].provided_min==30); /* BREAK default span */
    CHECK(c.marks[c.n_marks-1].tick_occ==240000); /* rest occ latched */
    CHECK(sf.stubs==sf.marks&&sf.stubs==(unsigned)c.n_marks); /* stub-first */
    /* view today framing */
    view_build(&c,300000,"2026-12-29","17:27:53",17*60+27,0,0,&v);
    CHECK(v.today&&strstr(v.line_frame,"TODAY")&&v.anchored);
    view_build(&c,300000,0,0,-1,0,0,&v);
    CHECK(!v.anchored&&strstr(v.line_date,"no anchor"));
    /* usb anchor recorded as mark + export includes wall/tz */
    CHECK(app_usb_anchor(&a,300000,300010,29976387,-300)>0);
    CHECK(c.marks[c.n_marks-1].phase==BABB_ANCHOR);
    CHECK(c.marks[c.n_marks-1].wall_epoch_min==29976387u);
    CHECK(c.marks[c.n_marks-1].provided_min==17*60+27);
    { char date[24],time[16]; int minute=-1;
      CHECK(app_wall_estimate(&a,300000+61000,date,sizeof date,
                              time,sizeof time,&minute));
      CHECK(!strcmp(date,"2026-12-29")&&!strcmp(time,"17:28:01"));
      CHECK(minute==17*60+28); }
    { char buf[8192]; int n=app_export_jsonl(&a,buf,sizeof buf);
      CHECK(n>0&&strstr(buf,"\"seq\":1")&&strstr(buf,"\"wall\":29976387")); }
    o.kind=G_BOTH_HOLD;o.tick_occ=310000;o.tick_commit=310600; app_gesture(&a,&o);
    CHECK(a.mode==APP_DAY_CLOSE);
    o.kind=G_RHOLD; app_gesture(&a,&o);
    CHECK(a.mode==APP_LOCKED&&!a.session_open&&a.day_closed);
    storage_file_close(&sf);
    printf("port: %d checks, %d failures\n",checks,fails);
    return fails?1:0;
}
