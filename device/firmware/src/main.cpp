/* Babb PI next iteration — T-QT Pro port wiring.
 * Pins (Setup211, verified 2026-12-28): MOSI2 SCLK3 CS5 DC6 RST1 BL10,
 * GC9A01 128x128 rotation 2; buttons left GPIO0 right GPIO47.
 * Profile-first, not standardized wire format (D-31). */
#include <Arduino.h>
#include <TFT_eSPI.h>
extern "C" {
#include "../../core/babb.h"
#include "../../port/gesture.h"
#include "../../port/view.h"
#include "../../port/app.h"
#include "../../port/grid.h"
#include "../../port/flash_journal.h"
}
#include "storage_flash.h"
static TFT_eSPI tft;
static babb_core core; static babb_app app; static gesture_classifier gc;
static babb_journal_flash journal; static int journal_ok=0;
static uint32_t boot_id=0; static unsigned replay_overflow=0;
static int replay_cb(void*,const babb_mark*m){
    if(babb_replay_mark(&core,m)){ replay_overflow++; return 0; }
    return 0;
}
static int serial_writer(void*,const char*buf,unsigned len){
    return Serial.write((const uint8_t*)buf,len)==len?0:-1;
}
static void print_status(){
    Serial.printf("JOURNAL ok=%d marks=%u stubs=%u gaps=%u torn=%u "
                  "append=%u free=%u cap_marks=%u core_marks=%u "
                  "next_seq=%u overflow=%u\n",
        journal_ok,journal.marks,journal.stubs,journal.gaps,
        (unsigned)journal.torn_bytes,(unsigned)journal.append_off,
        (unsigned)bjf_free(&journal),bjf_capacity_marks(&journal),
        (unsigned)core.n_marks,core.next_seq,replay_overflow);
    Serial.printf("ANCHOR wall=%u tz=%d boot=%u\n",
        app.wall_epoch_min,(int)app.tz_offset_min,app.anchor_boot);
}
/* Wall placement comes from the anchor journal mark via
 * app_wall_estimate (same boot only); no volatile date/time. */
static uint64_t mono_ms(){ return (uint64_t)esp_timer_get_time()/1000; }
static void draw(){
    if(app.mode==APP_GRID){ grid_view gv; grid_view_build(&app.grid,&gv);
        tft.fillScreen(TFT_BLACK); tft.setTextColor(TFT_WHITE,TFT_BLACK);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(gv.line_title,64,14,2);
        tft.drawString(gv.line_prefix,64,32,2);
        for(int i=0;i<3;i++) tft.drawString(gv.line_cand[i],64,50+i*14,2);
        for(int r=0;r<3;r++) tft.drawString(gv.line_grid[r],64,96+r*12,1);
        return; }
    babb_view v;
    const char *ov = !journal_ok ? "NO JOURNAL"
                   : app.mode==APP_REST_SELECT ? "REST? L=rest R=BREAK"
                   : app.mode==APP_LOCKED ? "locked both-hold" : 0;
    char date_str[24]="",time_str[16]=""; int wall_minute=-1;
    app_wall_estimate(&app,mono_ms(),date_str,sizeof date_str,
                      time_str,sizeof time_str,&wall_minute);
    view_build(&core,mono_ms(),date_str,time_str,wall_minute,0,ov,&v);
    tft.fillScreen(TFT_BLACK); tft.setTextColor(TFT_WHITE,TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(v.line_date,64,24,2);
    tft.drawString(v.line_time,64,44,4);
    tft.drawString(v.line_frame,64,68,2);   /* today framing D-28 */
    tft.drawString(v.line_state,64,88,2);
    tft.drawString(v.line_totals,64,106,1);
}
void setup(){
    Serial.begin(115200);
    pinMode(0,INPUT_PULLUP); pinMode(47,INPUT_PULLUP);
    tft.init(); tft.setRotation(2); tft.fillScreen(TFT_BLACK);
    boot_id=(uint32_t)esp_random();
    /* Binary journal on its raw partition (D-34): recover to last
     * good record, replay into core, restore running/held state.
     * If the partition is absent, storage writes refuse loudly
     * (face shows NO JOURNAL) rather than keeping punches in RAM. */
    journal_ok = storage_flash_open(&journal)==0;
    babb_init(&core,boot_id,bjf_storage(&journal));
    if(journal_ok){
        bjf_replay(&journal,replay_cb,0);
        if(journal.max_seq>=core.next_seq)
            core.next_seq=journal.max_seq+1; /* gap seqs never reused */
    }
    app_init(&app,&core); app_restore_state(&app); gesture_init(&gc);
    print_status();
    draw();
}
void loop(){
    static int lvl[2]={1,1}; gesture g;
    int pins[2]={0,47};
    for(int b=0;b<2;b++){ int l=digitalRead(pins[b]);
        if(l!=lvl[b]){ lvl[b]=l; gesture_edge(&gc,b,l==LOW,mono_ms()); } }
    while(gesture_poll(&gc,mono_ms(),&g)){ app_gesture(&app,&g); draw(); }
    /* USB serial: "ANCHOR <epoch_min> <tz_offset_min>" (babb-sync;
     * recorded as journal mark), "EXPORT"
     * (streaming JSONL from the journal partition), "STATUS", or
     * "FORMAT-JOURNAL CONFIRM" (erases journal partition only).
     * Physical possession = authority for now. */
    if(Serial.available()){
        String line=Serial.readStringUntil('\n');
        if(line.startsWith("ANCHOR ")){
            unsigned wall; int tz;
            if(sscanf(line.c_str(),"ANCHOR %u %d",&wall,&tz)==2){
                uint32_t seq=app_usb_anchor(&app,mono_ms(),mono_ms(),wall,tz);
                Serial.printf("ANCHOR-%s seq=%u wall=%u tz=%d\n",
                              seq?"OK":"FAIL",seq,wall,tz);
                draw();
            } else Serial.println("ANCHOR-FAIL parse");
        } else if(line.startsWith("EXPORT")){
            /* Streamed from flash, line by line: no RAM ceiling. */
            int n=bjf_export_jsonl(&journal,serial_writer,0);
            Serial.printf("EXPORT-END bytes=%d\n",n);
        } else if(line.startsWith("STATUS")){
            print_status();
        } else if(line.startsWith("FORMAT-JOURNAL CONFIRM")){
            if(bjf_format(&journal)==0){
                journal_ok=1; replay_overflow=0;
                babb_init(&core,boot_id,bjf_storage(&journal));
                app_init(&app,&core); draw();
            }
            print_status();
        }
    }
    delay(2);
}
