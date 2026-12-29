#include "journal.h"
#include <string.h>
#include <stdio.h>
static void put16(uint8_t*p,uint16_t v){p[0]=v;p[1]=v>>8;}
static void put32(uint8_t*p,uint32_t v){int i;for(i=0;i<4;i++)p[i]=v>>(8*i);}
static void put64(uint8_t*p,uint64_t v){int i;for(i=0;i<8;i++)p[i]=v>>(8*i);}
static uint16_t get16(const uint8_t*p){return p[0]|(p[1]<<8);}
static uint32_t get32(const uint8_t*p){uint32_t v=0;int i;for(i=3;i>=0;i--)v=(v<<8)|p[i];return v;}
static uint64_t get64(const uint8_t*p){uint64_t v=0;int i;for(i=7;i>=0;i--)v=(v<<8)|p[i];return v;}
uint32_t bj_crc32(const uint8_t*p,size_t n){uint32_t c=0xFFFFFFFFu;size_t i;int k;
 for(i=0;i<n;i++){c^=p[i];for(k=0;k<8;k++)c=(c>>1)^(0xEDB88320u&(0-(c&1)));}return ~c;}
/* Record: [0..1]magic 'B','J' [2]version [3]type 1=stub 2=mark
 * [4..5]payload_len [6..9]seq [10..13]prev_chain [14..15]reserved0
 * payload, then crc32 u32 over header+payload. Chain = that crc. */
static size_t rec_size(size_t payload){return BJ_HDR+payload+4;}
static int append_rec(babb_journal*j,uint8_t type,uint32_t seq,
                      const uint8_t*payload,size_t plen){
 size_t need=rec_size(plen); uint8_t*h;
 if(j->len+need>j->cap) return -1; /* capacity: refuse, never wrap */
 h=j->buf+j->len; memset(h,0,BJ_HDR);
 h[0]='B';h[1]='J';h[2]=BJ_VERSION;h[3]=type;
 put16(h+4,(uint16_t)plen); put32(h+6,seq); put32(h+10,j->chain);
 memcpy(h+BJ_HDR,payload,plen);
 put32(h+BJ_HDR+plen,bj_crc32(h,BJ_HDR+plen));
 j->chain=get32(h+BJ_HDR+plen); j->len+=need; return 0;}
void bj_init(babb_journal*j,uint8_t*buf,size_t cap){
 memset(j,0,sizeof*j); j->buf=buf;j->cap=cap;}
int bj_write_stub(void*ctx,uint32_t seq,uint64_t tick,uint32_t boot){
 babb_journal*j=ctx; uint8_t p[BJ_STUB_PAYLOAD];
 put64(p,tick); put32(p+8,boot);
 if(append_rec(j,1,seq,p,sizeof p)){return -1;} j->stubs++; return 0;}
int bj_write_mark(void*ctx,const babb_mark*m){
 babb_journal*j=ctx; uint8_t p[BJ_MARK_PAYLOAD]; memset(p,0,sizeof p);
 put64(p,m->tick_occ); put64(p+8,m->tick_commit);
 put32(p+16,m->boot_id); put32(p+20,m->instance); put32(p+24,m->cite);
 p[28]=m->cls;p[29]=m->phase;p[30]=m->stratum;p[31]=m->sanctioned;
 put16(p+32,m->provided_min); memcpy(p+34,m->assoc,8);
 put32(p+44,m->instance2); /* D-35 composite successor, v2 */
 if(append_rec(j,2,m->seq,p,sizeof p)){return -1;} j->marks++; return 0;}
babb_storage bj_storage(babb_journal*j){
 babb_storage s; s.ctx=j; s.write_stub=bj_write_stub; s.write_mark=bj_write_mark; return s;}
size_t bj_free(const babb_journal*j){return j->cap-j->len;}
unsigned bj_capacity_marks(const babb_journal*j){
 return (unsigned)(bj_free(j)/(rec_size(BJ_STUB_PAYLOAD)+rec_size(BJ_MARK_PAYLOAD)));}
static int scan(babb_journal*j,size_t existing,babb_mark*out,unsigned max,
                unsigned*nout){
 size_t off=0; uint32_t chain=0; unsigned recs=0,n=0;
 uint32_t stub_seqs[1024]; unsigned nstubs=0,i;
 j->stubs=j->marks=j->gaps=0;
 while(off+BJ_HDR+4<=existing){
  const uint8_t*h=j->buf+off; size_t plen,need; uint32_t crc;
  if(h[0]!='B'||h[1]!='J'||h[2]<BJ_VERSION_MIN||h[2]>BJ_VERSION)
   break; /* torn/foreign/unknown version: stop, never guess */
  if(h[3]!=1&&h[3]!=2) break;
  plen=get16(h+4); need=rec_size(plen);
  if(plen!=(h[3]==1?BJ_STUB_PAYLOAD:
            h[2]==1?BJ_MARK_PAYLOAD_V1:BJ_MARK_PAYLOAD)) break;
  if(off+need>existing) break;                     /* torn tail */
  if(get32(h+10)!=chain) break;                    /* chain break */
  crc=bj_crc32(h,BJ_HDR+plen);
  if(crc!=get32(h+BJ_HDR+plen)) break;             /* corruption */
  if(h[3]==1){ j->stubs++; if(nstubs<1024) stub_seqs[nstubs++]=get32(h+6); }
  else { const uint8_t*p=h+BJ_HDR; j->marks++;
   for(i=0;i<nstubs;i++) if(stub_seqs[i]==get32(h+6)) stub_seqs[i]=0;
   if(out&&n<max){ babb_mark*m=&out[n]; memset(m,0,sizeof*m);
    m->seq=get32(h+6); m->tick_occ=get64(p); m->tick_commit=get64(p+8);
    m->boot_id=get32(p+16); m->instance=get32(p+20); m->cite=get32(p+24);
    m->cls=p[28];m->phase=p[29];m->stratum=p[30];m->sanctioned=p[31];
    m->provided_min=get16(p+32); memcpy(m->assoc,p+34,8); m->assoc[7]=0;
    m->instance2 = h[2]>=2 ? get32(p+44) : 0; }
   n++; }
  chain=crc; off+=need; recs++;
 }
 for(i=0;i<nstubs;i++) if(stub_seqs[i]) j->gaps++;
 j->len=off; j->chain=chain; j->torn_bytes=existing-off;
 if(nout){*nout=n;} return (int)recs;}
unsigned bj_recover(babb_journal*j,size_t existing){
 if(existing>j->cap) existing=j->cap;
 return (unsigned)scan(j,existing,0,0,0);}
unsigned bj_replay(babb_journal*j,babb_mark*out,unsigned max){
 unsigned n=0; size_t torn=j->torn_bytes;
 scan(j,j->len,out,max,&n); j->torn_bytes=torn; /* preserve recovery report */
 return n<max?n:max;}
int bj_export_jsonl(babb_journal*j,char*buf,unsigned cap){
 static babb_mark tmp[256]; unsigned n=bj_replay(j,tmp,256),i,used=0;
 for(i=0;i<n;i++){ const babb_mark*m=&tmp[i]; int w;
  w=snprintf(buf+used,cap-used,
   "{\"seq\":%u,\"occ\":%llu,\"commit\":%llu,\"boot\":%u,\"inst\":%u,"
   "\"inst2\":%u,\"cite\":%u,\"cls\":%u,\"phase\":%u,\"stratum\":%u,\"sanc\":%u,"
   "\"prov\":%u,\"assoc\":\"%s\"}\n",m->seq,
   (unsigned long long)m->tick_occ,(unsigned long long)m->tick_commit,
   m->boot_id,m->instance,m->instance2,m->cite,m->cls,m->phase,m->stratum,
   m->sanctioned,m->provided_min,m->assoc);
  if(w<0||(unsigned)w>=cap-used){return -1;} used+=(unsigned)w; }
 return (int)used;}
