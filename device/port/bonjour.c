#include "bonjour.h"
#include <string.h>
void bonjour_init(bonjour*b,const char*code,const char*place,uint8_t offers){
    memset(b,0,sizeof *b); b->state=BJ_IDLE; b->selected=-1;
    if(code)strncpy(b->my_code,code,7);
    if(place)strncpy(b->my_place,place,8);
    b->my_offers=offers; }
unsigned bonjour_encode(const bonjour*b,uint8_t*buf,unsigned cap){
    if(cap<BONJOUR_PAYLOAD_LEN)return 0;
    memset(buf,0,BONJOUR_PAYLOAD_LEN);
    buf[0]='B';buf[1]='J';buf[2]=1;buf[3]=b->my_offers;
    memcpy(buf+4,b->my_code,7); memcpy(buf+11,b->my_place,8);
    buf[19]=1; /* asks open */
    return BONJOUR_PAYLOAD_LEN; }
int bonjour_decode(const uint8_t*buf,unsigned len,bonjour_peer*out){
    if(len<BONJOUR_PAYLOAD_LEN||buf[0]!='B'||buf[1]!='J'||buf[2]!=1)
        return -1;
    memset(out,0,sizeof *out);
    out->offers=buf[3];
    memcpy(out->code,buf+4,7); out->code[7]=0;
    memcpy(out->place,buf+11,8); out->place[8]=0;
    out->used=1; return 0; }
void bonjour_look(bonjour*b){ if(b->state==BJ_IDLE)b->state=BJ_LOOKING; }
void bonjour_stop(bonjour*b){ b->state=BJ_IDLE; b->selected=-1; }
int bonjour_seen(bonjour*b,const bonjour_peer*p,uint64_t now){
    int i,slot=-1;
    if(b->state!=BJ_LOOKING&&b->state!=BJ_IDLE)return -1;
    for(i=0;i<BONJOUR_MAX_PEERS;i++){
        if(b->peers[i].used&&!strcmp(b->peers[i].code,p->code)){slot=i;break;}
        if(!b->peers[i].used&&slot<0)slot=i; }
    if(slot<0)return -1;
    b->peers[slot]=*p; b->peers[slot].used=1;
    b->peers[slot].last_seen_tick=now;
    return slot; }
int bonjour_ask(bonjour*b,int peer,uint8_t offer){
    if(peer<0||peer>=BONJOUR_MAX_PEERS||!b->peers[peer].used)return -1;
    if(!(b->peers[peer].offers&offer))return -1; /* only what's offered */
    b->selected=peer; b->ask_offer=offer; b->state=BJ_WAITING;
    return 0; }
void bonjour_ask_result(bonjour*b,int granted,uint16_t grant_min,uint64_t now){
    if(b->state!=BJ_WAITING)return;
    if(granted){b->state=BJ_GRANTED;b->grant_min=grant_min;
        b->grant_until=now+(uint64_t)grant_min*60000;}
    else b->state=BJ_DENIED; }
void bonjour_incoming_ask(bonjour*b,int peer,uint8_t offer){
    if(peer<0||peer>=BONJOUR_MAX_PEERS||!b->peers[peer].used)return;
    b->selected=peer; b->ask_offer=offer; b->state=BJ_ASKED; }
int bonjour_answer(bonjour*b,int grant,uint16_t grant_min,uint64_t now){
    if(b->state!=BJ_ASKED)return -1;
    if(grant){b->state=BJ_GRANTED;b->grant_min=grant_min;
        b->grant_until=now+(uint64_t)grant_min*60000;}
    else b->state=BJ_DENIED;
    return 0; }
int bonjour_tick(bonjour*b,uint64_t now){
    int i,changed=0;
    if(b->state==BJ_GRANTED&&now>=b->grant_until){
        b->state=BJ_LOOKING;changed=1;} /* grant ends, scoped */
    for(i=0;i<BONJOUR_MAX_PEERS;i++)
        if(b->peers[i].used&&now>b->peers[i].last_seen_tick+120000){
            b->peers[i].used=0;changed=1;} /* stale presence fades */
    return changed; }
