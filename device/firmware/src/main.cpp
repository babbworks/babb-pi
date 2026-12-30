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
#include "../../port/ui.h"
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
/* UI v5 drawing: telemetry plain, bold state top-right, family
 * icon glyph + section colour left edge, NOW + SELECTED always.
 * Babb 'b' mark: placeholder 1-bit bitmap (real mark asset owed
 * from visual-trials); shape only, no meaning recorded. */
static const uint8_t b_mark[]={0x60,0x60,0x60,0x60,0x7c,0x66,0x66,0x7c,
  0x66,0x66,0x66,0x7c,0x60,0x60,0x00,0x00}; /* 8x16 'b' stem+bowl */
static void draw_icon(ui_icon ic,uint16_t col){
    tft.drawRect(2,2,12,12,col);
    tft.setTextColor(col,TFT_BLACK);tft.setTextDatum(MC_DATUM);
    const char*g=ic==UI_ICON_PUNCH?"o":ic==UI_ICON_HELD?"||":
      ic==UI_ICON_MOON?"C":ic==UI_ICON_LOCK?"#":ic==UI_ICON_FAULT?"!":
      ic==UI_ICON_NEARBY?"~":ic==UI_ICON_TOTALS?"=":ic==UI_ICON_TAG?">":"*";
    tft.drawString(g,8,8,1);}
static void draw(){
    static ui_context ctx; static char date_buf[24],time_buf[16]; date_buf[0]=time_buf[0]=0; /* static: ui_model+ctx overflow 8K loop stack */
    int log_full=journal_ok&&bjf_free(&journal)<200;
    app_ui_context(&app,mono_ms(),journal_ok,log_full,&ctx,date_buf,time_buf);
    /* rest/break counters from running REST instance */
    if(app.running&&app.running_cls==BABB_REST&&core.n_marks){
        ctx.rest_elapsed_ms=mono_ms()-core.marks[core.n_marks-1].tick_occ;
        ctx.rest_set_min=core.marks[core.n_marks-1].provided_min;
        ctx.rest_sanctioned=core.marks[core.n_marks-1].sanctioned;}
    ui_face face=app_current_face(&app,journal_ok,log_full);
    if(face==UI_FACE_REST&&ctx.rest_sanctioned)
        face=(ctx.rest_set_min&&ctx.rest_elapsed_ms>(uint64_t)ctx.rest_set_min*60000)
             ?UI_FACE_BREAK_OVER:UI_FACE_BREAK;
    static ui_model m; ui_build(face,&core,&ctx,
        (app.mode==APP_MENU||app.mode==APP_CODE_LIST||
         app.mode==APP_TOTALS||app.mode==APP_NEARBY)?&app.list:0,&m);
    tft.fillScreen(TFT_BLACK);
    tft.fillRect(0,0,3,128,m.color565); /* section colour */
    draw_icon(m.icon,m.color565);
    tft.setTextDatum(TR_DATUM);tft.setTextColor(TFT_WHITE,TFT_BLACK);
    tft.drawString(m.state,126,2,2);tft.drawString(m.state,125,2,2); /* bold */
    tft.setTextDatum(TL_DATUM);tft.setTextColor(TFT_GREEN,TFT_BLACK);
    tft.drawString(m.now,16,16,1);tft.drawString(m.selected,16,26,1);
    if(face==UI_FACE_START_HOLD||face==UI_FACE_START_AUTO){
        tft.drawBitmap(52,36,b_mark,8,16,TFT_GREEN);
        tft.setTextDatum(MC_DATUM);tft.drawString("BABB",64,66,4);
        tft.drawString("hold both",64,92,2);return;}
    if(m.big[0]){tft.setTextDatum(MC_DATUM);tft.setTextColor(TFT_WHITE,TFT_BLACK);
        tft.drawString(m.big,64,48,4);}
    tft.setTextDatum(TL_DATUM);tft.setTextColor(TFT_WHITE,TFT_BLACK);
    int y=m.big[0]?68:40;
    for(int i=0;i<UI_LINES&&y<112;i++){if(m.lines[i][0])tft.drawString(m.lines[i],8,y,1);y+=10;}
    if(m.has_list){int start=(int)m.list.cursor-2;if(start<0)start=0;
        for(int i=start;i<(int)m.list.n&&i<start+5;i++){
            char row[24];snprintf(row,sizeof row,"%s %s",
                i==(int)m.list.cursor?">":" ",m.list.items[i]);
            tft.setTextColor(i==(int)m.list.cursor?TFT_YELLOW:TFT_WHITE,TFT_BLACK);
            tft.drawString(row,8,62+(i-start)*11,2);}}
    tft.setTextColor(TFT_DARKGREY,TFT_BLACK);tft.setTextDatum(BL_DATUM);
    tft.drawString(m.hint,6,127,1);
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
    app.mode=APP_START; /* b mark, both-hold past it */
    print_status();
    draw();
}
void loop(){
    static int lvl[2]={1,1}; gesture g;
    int pins[2]={0,47};
    for(int b=0;b<2;b++){ int l=digitalRead(pins[b]);
        if(l!=lvl[b]){ lvl[b]=l; gesture_edge(&gc,b,l==LOW,mono_ms()); } }
    static uint64_t last_act=0,last_draw=0;
    while(gesture_poll(&gc,mono_ms(),&g)){ app_gesture(&app,&g);
        last_act=mono_ms(); draw(); }
    if(app.mode!=APP_START&&!app.sleeping&&mono_ms()-last_act>60000){
        app.sleeping=1;app.mode=APP_SLEEP;draw();} /* sleep face */
    if(mono_ms()-last_draw>1000){last_draw=mono_ms();
        if(app.running||app.mode==APP_SLEEP)draw();}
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
