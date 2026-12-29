#include "storage_nvs.h"
#include <Preferences.h>
static Preferences prefs;
static int w_stub(void*,uint32_t seq,uint64_t tick,uint32_t boot){
    char k[16]; snprintf(k,sizeof k,"s%u",seq);
    uint64_t v[2]={tick,boot};
    return prefs.putBytes(k,v,sizeof v)==sizeof v?0:-1;
}
static int w_mark(void*,const babb_mark*m){
    char k[16]; snprintf(k,sizeof k,"m%u",m->seq);
    return prefs.putBytes(k,m,sizeof *m)==sizeof *m?0:-1;
}
babb_storage storage_nvs_open(void){
    prefs.begin("babbnext",false);
    babb_storage st; st.ctx=0; st.write_stub=w_stub; st.write_mark=w_mark;
    return st;
}
