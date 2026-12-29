/* Characterization vs preview behaviour (OBS-001, audit): counting
 * clock WORK/RELATED/BREAK, totals replayed on boot, interrupted time
 * never invented, genesis only after human confirmation (modelled as
 * no marks before first punch). Preview limits stay labelled. */
#include "../core/babb.h"
#include "../port/app.h"
#include <stdio.h>
#include <string.h>
static int fails,checks;
#define CHECK(c) do{checks++; if(!(c)){fails++; printf("FAIL %d %s\n",__LINE__,#c);}}while(0)
int main(void){
    babb_core c; babb_app a; babb_totals t; gesture o;
    babb_storage none; memset(&none,0,sizeof none);
    babb_init(&c,1,none); app_init(&a,&c);
    CHECK(c.n_marks==0); /* nothing before human punch */
    o.kind=G_L1;o.tick_occ=0;o.tick_commit=10; app_gesture(&a,&o);
    o.kind=G_R2;o.tick_occ=3600000;o.tick_commit=3600010; app_gesture(&a,&o);
    babb_fold(&c,5400000,&t);
    CHECK(t.by_class_ms[BABB_WORK]==3600000);
    CHECK(t.by_class_ms[BABB_RELATED]==1800000);
    CHECK(t.work_incl_related_ms==5400000);
    /* replay: fold again identical (totals always replay #3) */
    { babb_totals t2; babb_fold(&c,5400000,&t2);
      CHECK(t2.work_incl_related_ms==t.work_incl_related_ms); }
    /* interrupted: open span past eval contributes only to eval, no invention */
    babb_fold(&c,5400000,&t); CHECK(t.open_instances==1);
    printf("characterization: %d checks, %d failures\n",checks,fails);
    return fails?1:0;
}
