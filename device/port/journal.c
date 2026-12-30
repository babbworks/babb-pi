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
static size_t encode_rec(uint8_t*buf,size_t cap,uint8_t type,uint32_t seq,
                         const uint8_t*payload,size_t plen,
                         uint32_t prev_chain,uint32_t*out_chain){
 size_t need=rec_size(plen);
 if(cap<need) return 0;
 memset(buf,0,BJ_HDR);
 buf[0]='B';buf[1]='J';buf[2]=BJ_VERSION;buf[3]=type;
 put16(buf+4,(uint16_t)plen); put32(buf+6,seq); put32(buf+10,prev_chain);
 memcpy(buf+BJ_HDR,payload,plen);
 put32(buf+BJ_HDR+plen,bj_crc32(buf,BJ_HDR+plen));
 if(out_chain) *out_chain=get32(buf+BJ_HDR+plen);
 return need;}
size_t bj_encode_stub(uint8_t*buf,size_t cap,uint32_t seq,uint64_t tick,
                      uint32_t boot,uint32_t prev_chain,uint32_t*out_chain){
 uint8_t p[BJ_STUB_PAYLOAD]; put64(p,tick); put32(p+8,boot);
 return encode_rec(buf,cap,1,seq,p,sizeof p,prev_chain,out_chain);}
size_t bj_encode_mark(uint8_t*buf,size_t cap,const babb_mark*m,
                      uint32_t prev_chain,uint32_t*out_chain){
 uint8_t p[BJ_MARK_PAYLOAD]; memset(p,0,sizeof p);
 put64(p,m->tick_occ); put64(p+8,m->tick_commit);
 put32(p+16,m->boot_id); put32(p+20,m->instance); put32(p+24,m->cite);
 p[28]=m->cls;p[29]=m->phase;p[30]=m->stratum;p[31]=m->sanctioned;
 put16(p+32,m->provided_min); memcpy(p+34,m->assoc,8);
 put32(p+44,m->instance2); /* D-35 composite successor, v2 */
 put32(p+48,m->wall_epoch_min); put16(p+52,(uint16_t)m->tz_offset_min);
 return encode_rec(buf,cap,2,m->seq,p,sizeof p,prev_chain,out_chain);}
int bj_decode_record(const uint8_t*buf,size_t avail,uint32_t prev_chain,
                     uint8_t*out_type,uint32_t*out_seq,babb_mark*out_mark,
                     size_t*out_len,uint32_t*out_chain){
 size_t plen,need; uint32_t crc;
 if(avail<BJ_HDR+4) return -1;
 if(buf[0]!='B'||buf[1]!='J'||buf[2]<BJ_VERSION_MIN||buf[2]>BJ_VERSION)
  return -1; /* torn/foreign/unknown version: never guess */
 if(buf[3]!=1&&buf[3]!=2) return -1;
 plen=get16(buf+4); need=rec_size(plen);
 if(plen!=(buf[3]==1?BJ_STUB_PAYLOAD:
           buf[2]==1?BJ_MARK_PAYLOAD_V1:
           buf[2]==2?BJ_MARK_PAYLOAD_V2:BJ_MARK_PAYLOAD)) return -1;
 if(avail<need) return -1;                        /* torn tail */
 if(get32(buf+10)!=prev_chain) return -1;         /* chain break */
 crc=bj_crc32(buf,BJ_HDR+plen);
 if(crc!=get32(buf+BJ_HDR+plen)) return -1;       /* corruption */
 if(out_type) *out_type=buf[3];
 if(out_seq) *out_seq=get32(buf+6);
 if(out_len) *out_len=need;
 if(out_chain) *out_chain=crc;
 if(out_mark&&buf[3]==2){ const uint8_t*p=buf+BJ_HDR;
  memset(out_mark,0,sizeof*out_mark);
  out_mark->seq=get32(buf+6); out_mark->tick_occ=get64(p);
  out_mark->tick_commit=get64(p+8); out_mark->boot_id=get32(p+16);
  out_mark->instance=get32(p+20); out_mark->cite=get32(p+24);
  out_mark->cls=p[28];out_mark->phase=p[29];out_mark->stratum=p[30];
  out_mark->sanctioned=p[31]; out_mark->provided_min=get16(p+32);
  memcpy(out_mark->assoc,p+34,8); out_mark->assoc[7]=0;
  out_mark->instance2 = buf[2]>=2 ? get32(p+44) : 0;
  out_mark->wall_epoch_min = buf[2]>=3 ? get32(p+48) : 0;
  out_mark->tz_offset_min = buf[2]>=3 ? (int16_t)get16(p+52) : 0; }
 return 0;}
int bj_format_mark_jsonl_chain(const babb_mark*m,uint32_t chain,
                               char*buf,unsigned cap){
 int w=snprintf(buf,cap,
  "{\"seq\":%u,\"occ\":%llu,\"commit\":%llu,\"boot\":%u,\"inst\":%u,"
  "\"inst2\":%u,\"cite\":%u,\"cls\":%u,\"phase\":%u,\"stratum\":%u,\"sanc\":%u,"
  "\"prov\":%u,\"assoc\":\"%s\",\"wall\":%u,\"tz\":%d,\"chain\":%u}\n",m->seq,
  (unsigned long long)m->tick_occ,(unsigned long long)m->tick_commit,
  m->boot_id,m->instance,m->instance2,m->cite,m->cls,m->phase,m->stratum,
  m->sanctioned,m->provided_min,m->assoc,m->wall_epoch_min,
  (int)m->tz_offset_min,chain);
 if(w<0||(unsigned)w>=cap) return -1;
 return w;}
int bj_format_mark_jsonl(const babb_mark*m,char*buf,unsigned cap){
 return bj_format_mark_jsonl_chain(m,0,buf,cap);}
void bj_init(babb_journal*j,uint8_t*buf,size_t cap){
 memset(j,0,sizeof*j); j->buf=buf;j->cap=cap;}
int bj_write_stub(void*ctx,uint32_t seq,uint64_t tick,uint32_t boot){
 babb_journal*j=ctx; size_t need; uint32_t chain;
 if(j->len+BJ_STUB_REC>j->cap) return -1;
 need=bj_encode_stub(j->buf+j->len,j->cap-j->len,seq,tick,boot,
                     j->chain,&chain);
 if(!need) return -1;
 j->chain=chain; j->len+=need; j->stubs++; return 0;}
int bj_write_mark(void*ctx,const babb_mark*m){
 babb_journal*j=ctx; size_t need; uint32_t chain;
 if(j->len+BJ_MARK_REC>j->cap) return -1;
 need=bj_encode_mark(j->buf+j->len,j->cap-j->len,m,j->chain,&chain);
 if(!need) return -1;
 j->chain=chain; j->len+=need; j->marks++; return 0;}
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
  uint8_t type; uint32_t seq,new_chain; size_t need; babb_mark m;
  if(bj_decode_record(j->buf+off,existing-off,chain,&type,&seq,&m,
                      &need,&new_chain)) break; /* torn: stop, never trust */
  if(type==1){ j->stubs++; if(nstubs<1024) stub_seqs[nstubs++]=seq; }
  else { j->marks++;
   for(i=0;i<nstubs;i++) if(stub_seqs[i]==seq) stub_seqs[i]=0;
   if(out&&n<max) out[n]=m;
   n++; }
  chain=new_chain; off+=need; recs++;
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
 size_t off=0; uint32_t chain=0; unsigned used=0;
 bj_recover(j,j->len);
 while(off<j->len){
  uint8_t type; uint32_t seq,nc; size_t need; babb_mark m;
  if(bj_decode_record(j->buf+off,j->len-off,chain,&type,&seq,&m,&need,&nc))
   break;
  if(type==2){ int w=bj_format_mark_jsonl_chain(&m,nc,buf+used,cap-used);
   if(w<0) return -1;
   used+=(unsigned)w; }
  chain=nc; off+=need; }
 return (int)used;}
