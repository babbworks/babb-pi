#include "view.h"
#include <string.h>
#include <stdio.h>
const char *babb_class_name(int cls){
    static const char *n[]={"WORK","LEARN","TEACH","RELATED","PAUSE","REST"};
    return (cls>=0&&cls<6)?n[cls]:"?";
}
void view_build(const babb_core *c,uint64_t eval,const char *date_str,
                const char *time_str,int minute_of_day,int day_offset,
                const char *state_override,babb_view *out){
    babb_totals t; memset(out,0,sizeof *out);
    babb_fold(c,eval,&t);
    out->anchored = minute_of_day>=0;
    snprintf(out->line_date,sizeof out->line_date,"%s",
             out->anchored&&date_str?date_str:"-- no anchor --");
    snprintf(out->line_time,sizeof out->line_time,"%s",
             out->anchored&&time_str?time_str:"--:--:--");
    out->today = out->anchored && babb_is_today(c,minute_of_day,day_offset);
    snprintf(out->line_frame,sizeof out->line_frame,"%s",
             out->today?"[ TODAY ]":(out->anchored?"[ NOT TODAY ]":"[ DAY ? ]"));
    if(state_override) snprintf(out->line_state,sizeof out->line_state,"%s",state_override);
    else if(t.open_instances) snprintf(out->line_state,sizeof out->line_state,
        "running x%u held x%u",t.open_instances,t.suspended_instances);
    else snprintf(out->line_state,sizeof out->line_state,"idle held x%u",t.suspended_instances);
    snprintf(out->line_totals,sizeof out->line_totals,"work+rel %lum rest %lum",
        (unsigned long)(t.work_incl_related_ms/60000),
        (unsigned long)(t.by_class_ms[BABB_REST]/60000));
}
