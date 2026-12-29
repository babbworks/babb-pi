#include "grid.h"
#include <string.h>
#include <stdio.h>
const char grid_chars[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-/";
#define NCHARS 38
void grid_init(babb_grid*g,const char*const*codes,unsigned n){
 unsigned i; memset(g,0,sizeof*g);
 if(n>GRID_MAX_CODES)n=GRID_MAX_CODES;
 for(i=0;i<n;i++){ strncpy(g->codes[i],codes[i],GRID_CODE_LEN-1); }
 g->n_codes=n; g->result=GRID_ACTIVE;}
unsigned grid_candidates(const babb_grid*g,unsigned*idx,unsigned max){
 unsigned i,n=0;
 for(i=0;i<g->n_codes;i++)
  if(strncmp(g->codes[i],g->prefix,g->prefix_len)==0){
   { if(idx&&n<max)idx[n]=i; n++; } }
 return n;}
static void confirm(babb_grid*g,const char*code){
 strncpy(g->selected,code,GRID_CODE_LEN-1);
 g->selected[GRID_CODE_LEN-1]=0; g->result=GRID_CONFIRMED;}
void grid_gesture(babb_grid*g,gesture_kind k){
 if(g->result!=GRID_ACTIVE)return;
 switch(k){
 case G_L1: g->cursor=(g->cursor+1)%NCHARS; break;
 case G_L2: g->cursor=(g->cursor+NCHARS-1)%NCHARS; break;
 case G_R1: g->cursor=(g->cursor+GRID_COLS)%NCHARS; break;
 case G_LHOLD:
  if(g->prefix_len<GRID_CODE_LEN-1){
   g->prefix[g->prefix_len++]=grid_chars[g->cursor];
   g->prefix[g->prefix_len]=0; } break;
 case G_RHOLD:
  if(g->prefix_len){g->prefix[--g->prefix_len]=0;} break;
 case G_R2: { unsigned idx[1];
  if(grid_candidates(g,idx,1)) confirm(g,g->codes[idx[0]]);
  else if(g->prefix_len) confirm(g,g->prefix); } break;
 case G_BOTH_HOLD: if(g->prefix_len)confirm(g,g->prefix); break;
 case G_BOTH1: g->result=GRID_CANCELLED; break;
 default: break; }}
void grid_view_build(const babb_grid*g,grid_view*out){
 unsigned idx[3],i,r,c; memset(out,0,sizeof*out);
 snprintf(out->line_title,sizeof out->line_title,"SELECT CODE");
 snprintf(out->line_prefix,sizeof out->line_prefix,"> %s_",g->prefix);
 out->n_cand=(int)grid_candidates(g,idx,3);
 for(i=0;i<3&&i<(unsigned)out->n_cand;i++)
  snprintf(out->line_cand[i],sizeof out->line_cand[i],"%s %s",
           i==0?">":" ",g->codes[idx[i]]);
 for(r=0;r<6;r++){ unsigned pos=0;
  for(c=0;c<GRID_COLS;c++){ unsigned ci=r*GRID_COLS+c; char ch;
   if(ci>=NCHARS){break;} ch=grid_chars[ci];
   if(ci==g->cursor) pos+=snprintf(out->line_grid[r]+pos,
        sizeof out->line_grid[r]-pos,"[%c]",ch);
   else pos+=snprintf(out->line_grid[r]+pos,
        sizeof out->line_grid[r]-pos," %c ",ch); } } }
