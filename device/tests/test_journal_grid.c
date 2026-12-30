#include "../core/babb.h"
#include "../port/journal.h"
#include "../port/grid.h"
#include "../port/app.h"
#include <stdio.h>
#include <string.h>
static int checks,fails;
#define CHECK(x) do{checks++;if(!(x)){fails++;printf("FAIL %d %s\n",__LINE__,#x);}}while(0)
static void tput16(uint8_t*p,unsigned v){p[0]=v;p[1]=v>>8;}
static void tput32(uint8_t*p,uint32_t v){int i;for(i=0;i<4;i++)p[i]=v>>(8*i);}
static void tput64(uint8_t*p,uint64_t v){int i;for(i=0;i<8;i++)p[i]=v>>(8*i);}
static size_t trec(uint8_t*buf,size_t off,int ver,int type,uint32_t seq,
                   uint32_t chain,const uint8_t*pay,size_t plen){
 uint8_t*h=buf+off; memset(h,0,16); h[0]='B';h[1]='J';h[2]=ver;h[3]=type;
 tput16(h+4,plen); tput32(h+6,seq); tput32(h+10,chain);
 memcpy(h+16,pay,plen); tput32(h+16+plen,bj_crc32(h,16+plen));
 return off+16+plen+4; }
static uint32_t tchain(const uint8_t*buf,size_t off,size_t plen){
 const uint8_t*p=buf+off+16+plen;
 return p[0]|(p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
static uint8_t buf[8192];
int main(void){
 /* journal: stub+mark via core, recover, replay, export */
 babb_journal j; bj_init(&j,buf,sizeof buf);
 babb_core c; babb_init(&c,42,bj_storage(&j));
 uint32_t inst=babb_punch_begin(&c,BABB_WORK,1000,1010);
 babb_punch_end(&c,inst,61000,61010);
 CHECK(j.stubs==2&&j.marks==2&&j.gaps==0);
 size_t good=j.len; CHECK(bj_free(&j)==sizeof buf-good);
 CHECK(bj_capacity_marks(&j)>0);
 babb_journal r; bj_init(&r,buf,sizeof buf);
 CHECK(bj_recover(&r,good)==4&&r.len==good&&r.torn_bytes==0);
 babb_mark out[8]; CHECK(bj_replay(&r,out,8)==2);
 CHECK(out[0].cls==BABB_WORK&&out[0].tick_occ==1000&&out[1].phase==BABB_END);
 char js[4096]; int n=bj_export_jsonl(&r,js,sizeof js);
 CHECK(n>0&&strstr(js,"\"seq\":1")&&strstr(js,"\"occ\":1000"));
 /* crash after stub: typed gap, mark absent */
 bj_write_stub(&j,99,70000,42);
 babb_journal r2; bj_init(&r2,buf,sizeof buf);
 bj_recover(&r2,j.len); CHECK(r2.gaps==1&&r2.marks==2);
 /* torn write: truncate mid-record, recover to last good */
 babb_journal r3; bj_init(&r3,buf,sizeof buf);
 bj_recover(&r3,j.len-5); CHECK(r3.len==good&&r3.torn_bytes>0);
 /* corruption: flip payload byte, chain/crc stops recovery there */
 buf[20]^=0xFF;
 babb_journal r4; bj_init(&r4,buf,sizeof buf);
 bj_recover(&r4,good); CHECK(r4.len==0&&r4.marks==0); /* corruption in first stub */
 buf[20]^=0xFF;
 /* capacity refusal: tiny buffer refuses, never wraps */
 { static uint8_t tiny[40]; babb_journal tj; bj_init(&tj,tiny,sizeof tiny);
   CHECK(bj_write_stub(&tj,1,0,1)==0);
   babb_mark m; memset(&m,0,sizeof m); m.seq=1;
   CHECK(bj_write_mark(&tj,&m)!=0); CHECK(tj.len==32); }
 /* v1 journal readable; v2 composite lap appends on same chain (D-35) */
 { static uint8_t vb[8192]; uint8_t pay[48]; size_t off=0; uint32_t ch;
   memset(pay,0,sizeof pay); tput64(pay,1000); tput32(pay+8,42);
   off=trec(vb,off,1,1,1,0,pay,12); ch=tchain(vb,0,12);
   memset(pay,0,sizeof pay); tput64(pay,1000); tput64(pay+8,1010);
   tput32(pay+16,42); tput32(pay+20,1); pay[28]=BABB_WORK;
   pay[29]=BABB_BEGIN;
   off=trec(vb,off,1,2,1,ch,pay,44);
   babb_journal vj; bj_init(&vj,vb,sizeof vb);
   CHECK(bj_recover(&vj,off)==2&&vj.marks==1&&vj.gaps==0);
   babb_mark vo[4]; CHECK(bj_replay(&vj,vo,4)==1&&vo[0].instance2==0);
   babb_core vc; babb_init(&vc,42,bj_storage(&vj));
   vc.marks[0]=vo[0]; vc.n_marks=1; vc.next_seq=2; vc.next_instance=2;
   CHECK(babb_lap(&vc,1,BABB_LEARN,61000,61010)==2);
   CHECK(bj_recover(&vj,vj.len)==4&&vj.marks==2);
   CHECK(bj_replay(&vj,vo,4)==2&&vo[1].phase==BABB_LAP&&
         vo[1].instance==1&&vo[1].instance2==2&&vo[1].cls==BABB_LEARN); }
 /* anchor mark: journal round-trip, replay restores placement,
  * estimate same-boot only, export carries wall/tz/chain */
 { static uint8_t ab[8192]; babb_journal aj; bj_init(&aj,ab,sizeof ab);
   babb_core ac; babb_init(&ac,7,bj_storage(&aj));
   babb_app aa; app_init(&aa,&ac);
   CHECK(app_usb_anchor(&aa,5000,5010,29976387u,-300)==1);
   CHECK(aj.marks==1&&aj.gaps==0);
   babb_journal ar; bj_init(&ar,ab,sizeof ab);
   CHECK(bj_recover(&ar,aj.len)==2);
   babb_mark ao[4]; CHECK(bj_replay(&ar,ao,4)==1);
   CHECK(ao[0].phase==BABB_ANCHOR&&ao[0].wall_epoch_min==29976387u&&
         ao[0].tz_offset_min==-300&&ao[0].provided_min==17*60+27);
   char ajs[1024]; int an=bj_export_jsonl(&ar,ajs,sizeof ajs);
   CHECK(an>0&&strstr(ajs,"\"wall\":29976387")&&strstr(ajs,"\"tz\":-300")&&
         strstr(ajs,"\"chain\":"));
   /* reboot: placement restored as evidence, estimate refuses
    * cross-boot (dead time never invented) */
   babb_core ac2; babb_init(&ac2,8,bj_storage(&ar));
   CHECK(babb_replay_mark(&ac2,&ao[0])==0);
   babb_app aa2; app_init(&aa2,&ac2); app_restore_state(&aa2);
   CHECK(aa2.wall_epoch_min==29976387u&&aa2.anchor_boot==7);
   char date[24],time[16]; int minute=-1;
   CHECK(!app_wall_estimate(&aa2,6000,date,sizeof date,time,sizeof time,&minute));
   /* same boot restore: estimate works */
   babb_core ac3; babb_init(&ac3,7,bj_storage(&ar));
   babb_replay_mark(&ac3,&ao[0]);
   babb_app aa3; app_init(&aa3,&ac3); app_restore_state(&aa3);
   CHECK(app_wall_estimate(&aa3,5000+3600000,date,sizeof date,
                           time,sizeof time,&minute));
   CHECK(!strcmp(date,"2026-12-29")&&!strcmp(time,"18:27:00")); }
 /* grid: prefix search, navigation, confirm/cancel */
 const char*codes[]={"01","02","07","12","G","BB","BK","G-07"};
 babb_grid g; grid_init(&g,codes,8);
 CHECK(grid_candidates(&g,0,0)==8);
 grid_gesture(&g,G_L1); CHECK(g.cursor==1);
 grid_gesture(&g,G_R1); CHECK(g.cursor==7);
 grid_gesture(&g,G_L2); CHECK(g.cursor==6);
 /* select '0' then '7' -> candidate 07 */
 grid_init(&g,codes,8);
 grid_gesture(&g,G_LHOLD); CHECK(strcmp(g.prefix,"0")==0);
 CHECK(grid_candidates(&g,0,0)==3);
 for(int i=0;i<7;i++)grid_gesture(&g,G_L1);
 grid_gesture(&g,G_LHOLD); CHECK(strcmp(g.prefix,"07")==0);
 CHECK(grid_candidates(&g,0,0)==1);
 grid_gesture(&g,G_R2);
 CHECK(g.result==GRID_CONFIRMED&&strcmp(g.selected,"07")==0);
 /* backspace + cancel */
 grid_init(&g,codes,8); grid_gesture(&g,G_LHOLD);
 grid_gesture(&g,G_RHOLD); CHECK(g.prefix_len==0);
 grid_gesture(&g,G_BOTH1); CHECK(g.result==GRID_CANCELLED);
 /* confirm prefix as-is (new code) */
 grid_init(&g,codes,8);
 for(int i=0;i<10;i++)grid_gesture(&g,G_L1); /* 'A' */
 grid_gesture(&g,G_LHOLD); grid_gesture(&g,G_BOTH_HOLD);
 CHECK(g.result==GRID_CONFIRMED&&strcmp(g.selected,"A")==0);
 /* view model */
 grid_init(&g,codes,8); grid_view v; grid_view_build(&g,&v);
 CHECK(strstr(v.line_title,"SELECT")&&v.n_cand==8);
 CHECK(strstr(v.line_grid[0],"[0]"));
 /* app integration: punch, both1 menu (CODE preset), pick attaches tray facet */
 { static uint8_t b2[8192]; babb_journal jj; bj_init(&jj,b2,sizeof b2);
   babb_core cc; babb_init(&cc,7,bj_storage(&jj));
   babb_app a; app_init(&a,&cc);
   gesture gg; memset(&gg,0,sizeof gg);
   gg.kind=G_L1; gg.tick_occ=1000; gg.tick_commit=1010; app_gesture(&a,&gg);
   gg.kind=G_BOTH1; app_gesture(&a,&gg); CHECK(a.mode==APP_MENU);
   gg.kind=G_RHOLD; app_gesture(&a,&gg); CHECK(a.mode==APP_GRID);
   gg.kind=G_R1; app_gesture(&a,&gg); /* list: -- none -- -> 01 */
   gg.kind=G_RHOLD; app_gesture(&a,&gg); /* pick 01, tray facet */
   CHECK(a.mode==APP_NORMAL);
   int found=0; for(size_t i=0;i<cc.n_marks;i++)
     if(cc.marks[i].phase==BABB_FACET&&strcmp(cc.marks[i].assoc,"01")==0)found=1;
   CHECK(found); }
 printf("journal-grid: %d checks, %d failures\n",checks,fails);
 return fails?1:0;
}
