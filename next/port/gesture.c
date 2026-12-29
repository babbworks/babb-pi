#include "gesture.h"
#include <string.h>
void gesture_init(gesture_classifier *g){ memset(g,0,sizeof *g); }
void gesture_edge(gesture_classifier *g,int btn,int down,uint64_t tick){
    if(btn<0||btn>1) return;
    if(tick-g->last_edge[btn]<GEST_DEBOUNCE_MS && g->last_edge[btn]) return;
    if(down==g->down[btn]) return;
    g->last_edge[btn]=tick; g->down[btn]=down;
    if(down){
        g->edge_tick[btn]=tick; g->hold_fired[btn]=0;
        if(g->down[1-btn] && tick-g->edge_tick[1-btn]<=GEST_BOTH_MS){
            g->both_active=1; g->both_occ=g->edge_tick[1-btn];
            g->both_hold_fired=0;
            g->pending_single[0]=g->pending_single[1]=0;
        }
    } else {
        if(g->both_active){
            if(!g->down[0]&&!g->down[1]) g->both_active=2; /* emit on poll */
            return;
        }
        if(g->hold_fired[btn]) return;
        if(tick-g->edge_tick[btn]>=GEST_HOLD_MS) return; /* hold via poll */
        if(g->pending_single[btn] && tick<=g->pending_until[btn]+GEST_DOUBLE_MS){
            g->pending_single[btn]=2; /* double, emit on poll */
            g->pending_occ[btn]=g->pending_occ[btn]; /* first press occ */
        } else {
            g->pending_single[btn]=1;
            g->pending_occ[btn]=g->edge_tick[btn];
            g->pending_until[btn]=tick+GEST_DOUBLE_MS;
        }
    }
}
int gesture_poll(gesture_classifier *g,uint64_t now,gesture *out){
    int b;
    if(g->both_active==2){ g->both_active=0;
        out->kind=G_BOTH1; out->tick_occ=g->both_occ; out->tick_commit=now; return 1; }
    if(g->both_active==1 && g->down[0]&&g->down[1] && !g->both_hold_fired
       && now-g->both_occ>=GEST_HOLD_MS){ g->both_hold_fired=1; g->both_active=0;
        out->kind=G_BOTH_HOLD; out->tick_occ=g->both_occ; out->tick_commit=now; return 1; }
    for(b=0;b<2;b++){
        if(g->pending_single[b]==2){ g->pending_single[b]=0;
            out->kind=b?G_R2:G_L2; out->tick_occ=g->pending_occ[b];
            out->tick_commit=now; return 1; }
        if(g->down[b]&&!g->hold_fired[b]&&!g->both_active
           && now-g->edge_tick[b]>=GEST_HOLD_MS){ g->hold_fired[b]=1;
            g->pending_single[b]=0;
            out->kind=b?G_RHOLD:G_LHOLD; out->tick_occ=g->edge_tick[b];
            out->tick_commit=now; return 1; }
        if(g->pending_single[b]==1&&now>g->pending_until[b]){
            g->pending_single[b]=0;
            out->kind=b?G_R1:G_L1; out->tick_occ=g->pending_occ[b];
            out->tick_commit=now; return 1; }
    }
    return 0;
}
