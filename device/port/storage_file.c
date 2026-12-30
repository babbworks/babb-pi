#include "storage_file.h"
static int w_stub(void *ctx,uint32_t seq,uint64_t tick,uint32_t boot){
    storage_file *s=ctx; if(!s->f) return -1;
    fprintf(s->f,"S %u %llu %u\n",seq,(unsigned long long)tick,boot);
    fflush(s->f); s->stubs++; return 0; }
static int w_mark(void *ctx,const babb_mark *m){
    storage_file *s=ctx; if(!s->f) return -1;
    if(s->fail_mark_after_stub){ s->fail_mark_after_stub=0; return -1; }
    fprintf(s->f,"M %u %llu %u %u %u\n",m->seq,
      (unsigned long long)m->tick_occ,m->instance,m->cls,m->phase);
    fflush(s->f); s->marks++; return 0; }
babb_storage storage_file_open(storage_file *s,const char *path){
    babb_storage st; s->stubs=s->marks=0; s->fail_mark_after_stub=0;
    s->f=fopen(path,"a"); st.ctx=s; st.write_stub=w_stub; st.write_mark=w_mark;
    return st; }
void storage_file_close(storage_file *s){ if(s->f) fclose(s->f); s->f=0; }
