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
#include "../../port/font_smooth.h"
#include "../../port/bonjour.h"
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
/* Lab drawing: true-scale budget, symbols/icons bitmaps.
 * NOW/SELECTED retained in model; header shows bare time.
 * Babb 'b' mark: placeholder 1-bit bitmap (real mark asset owed
 * from visual-trials); shape only, no meaning recorded. */
static const uint8_t b_mark[]={0x60,0x60,0x60,0x60,0x7c,0x66,0x66,0x7c,
  0x66,0x66,0x66,0x7c,0x60,0x60,0x00,0x00}; /* 8x16 'b' stem+bowl */
/* True-scale drawing (lab): header state+bare time / rule / token
 * row / one big / <=3 rows / rule / hint. Dense rows: smooth font
 * via font_smooth.h anti-aliased glyphs. */
static void draw_bmp9(const uint16_t*b,int x,int y,uint16_t col){
    for(int j=0;j<9;j++)for(int i=0;i<9;i++)
        if(b[j]&(1<<(8-i)))tft.fillRect(x+i,y+j,1,1,col);}
static void draw_token(ui_token t,int x,int y,uint16_t col){
    if(t==UI_TOKEN_PUNCHED)tft.fillCircle(x,y,4,col);
    else if(t==UI_TOKEN_REPORTED)tft.drawCircle(x,y,4,col);
    else if(t==UI_TOKEN_PLANNED){for(int a=0;a<8;a+=2)
        tft.drawPixel(x+(a<4?4-a:a-4),y+(a%4<2?-4:4),col);}}
/* Smooth anti-aliased dense text (font_smooth.h): 4-bit alpha
 * blended over background. Dense rows only; punch faces keep
 * large bitmap type. */
static uint16_t blend565(uint16_t fg,uint16_t bg,unsigned a){ /* a 0..15 */
    unsigned fr=(fg>>11)&31,fgc=(fg>>5)&63,fb=fg&31;
    unsigned br=(bg>>11)&31,bgc=(bg>>5)&63,bb=bg&31;
    return (uint16_t)(((br+(fr-br)*a/15)<<11)|
                      ((bgc+(fgc-bgc)*a/15)<<5)|(bb+(fb-bb)*a/15));}
static int smooth_width(const char*s){int w=0;
    for(;*s;s++){unsigned c=(unsigned char)*s;
        if(c<32||c>126)c='?';
        w+=SMOOTH_GLYPHS[c-32].adv;} return w;}
static void draw_smooth(const char*s,int x,int y,uint16_t col){
    for(;*s;s++){unsigned c=(unsigned char)*s;
        if(c<32||c>126)c='?';
        const smooth_glyph*g=&SMOOTH_GLYPHS[c-32];
        for(int j=0;j<g->h;j++)for(int i=0;i<g->w;i++){
            unsigned idx=(unsigned)(j*g->w+i);
            uint8_t byte=SMOOTH_DATA[g->off+idx/2];
            unsigned a=idx%2?byte&15:byte>>4;
            if(a)tft.drawPixel(x+g->x0+i,y+g->y0+j,
                               blend565(col,UI_COL_BG,a));}
        x+=g->adv;}}
static void draw(){
    static ui_context ctx; static char date_buf[24],time_buf[16]; date_buf[0]=time_buf[0]=0;
    int log_full=journal_ok&&bjf_free(&journal)<200;
    app_ui_context(&app,mono_ms(),journal_ok,log_full,&ctx,date_buf,time_buf);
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
         app.mode==APP_TOTALS||app.mode==APP_NEARBY||
         app.mode==APP_HELD_OFFER||app.mode==APP_REST_SPAN||
         app.mode==APP_DAY||app.mode==APP_HELP||
         app.mode==APP_HISTORY||app.mode==APP_CORRECT||
         app.mode==APP_ADD_KIND||app.mode==APP_ADD_CODE||
         app.mode==APP_ADD_DAY||app.mode==APP_ADD_HOUR||
         app.mode==APP_ADD_MIN||app.mode==APP_ADD_LEN)?&app.list:0,&m);
    /* Colour roles: PRIMARY data, MUTED labels/hint, accent
     * state/token/icon/cursor, RULE hairlines (ui.h). */
    tft.fillScreen(UI_COL_BG);
    draw_bmp9(UI_ICON_BITMAPS[m.icon],4,4,m.color565);
    tft.setTextDatum(TL_DATUM);tft.setTextColor(m.color565,UI_COL_BG);
    tft.drawString(m.state,17,2,2);
    tft.setTextDatum(TR_DATUM);tft.setTextColor(UI_COL_PRIMARY,UI_COL_BG);
    tft.drawString(m.header_time,124,2,2);
    tft.drawFastHLine(4,UI_RULE_TOP,120,UI_COL_RULE);
    if(face==UI_FACE_START_HOLD||face==UI_FACE_START_AUTO){
        tft.drawBitmap(60,34,b_mark,8,16,m.color565);
        tft.setTextDatum(MC_DATUM);tft.setTextColor(UI_COL_PRIMARY,UI_COL_BG);
        tft.drawString("BABB",64,66,4);
        tft.setTextColor(UI_COL_MUTED,UI_COL_BG);
        tft.drawString("hold both",64,94,2);
        return;}
    draw_token(m.token,11,UI_TOKEN_Y+4,m.color565);
    tft.setTextDatum(TL_DATUM);tft.setTextColor(UI_COL_MUTED,UI_COL_BG);
    tft.drawString(m.token_label,22,UI_TOKEN_Y,1);
    /* Visible back path token-row right; status wins on punch
     * faces where RUN/HELD counts matter more. */
    {const char*tr=m.status[0]?m.status:m.path;
     if(tr[0]){tft.setTextDatum(TR_DATUM);
        tft.drawString(tr,124,UI_TOKEN_Y,1);}}
    if(m.big[0]){tft.setTextDatum(MC_DATUM);
        tft.setTextColor(UI_COL_PRIMARY,UI_COL_BG);
        tft.drawString(m.big,64,UI_BIG_CY,4);}
    if(m.has_list){int start=(int)m.list.cursor-1;if(start<0)start=0;
        if(start+4>(int)m.list.n)start=m.list.n>4?(int)m.list.n-4:0;
        for(int i=start;i<(int)m.list.n&&i<start+4;i++){
            int ry=UI_LIST_Y+(i-start)*UI_ROW_PITCH;
            int cur=i==(int)m.list.cursor;
            if(cur)tft.fillRect(2,ry-2,124,15,m.color565);
            if(m.list.icons[i]>=0)
                draw_bmp9(UI_ICON_BITMAPS[m.list.icons[i]],6,ry+2,
                          cur?UI_COL_BG:m.color565);
            tft.setTextDatum(TL_DATUM);
            tft.setTextColor(cur?UI_COL_BG:UI_COL_PRIMARY,
                             cur?m.color565:UI_COL_BG);
            tft.drawString(m.list.items[i],m.list.icons[i]>=0?20:10,ry,2);}}
    else if(m.dense){
        for(unsigned i=0;i<m.n_dense&&i<6;i++){
            int ry=UI_DENSE_Y+(int)i*UI_DENSE_PITCH;
            if(m.dense_rows[i].sym>=0)
                draw_bmp9(UI_SYM_BITMAPS[m.dense_rows[i].sym],6,ry,
                          UI_SYM_COLORS[m.dense_rows[i].sym]);
            draw_smooth(m.dense_rows[i].label,22,ry+1,UI_COL_PRIMARY);
            draw_smooth(m.dense_rows[i].value,
                        124-smooth_width(m.dense_rows[i].value),ry+1,
                        UI_COL_PRIMARY);}
        if(m.n_rows){int ry=UI_DENSE_Y+6*UI_DENSE_PITCH+4;
            tft.drawFastHLine(4,ry-3,120,UI_COL_RULE);
            tft.setTextDatum(TL_DATUM);tft.setTextColor(UI_COL_MUTED,UI_COL_BG);
            tft.drawString(m.rows[0].label,6,ry,1);
            tft.setTextDatum(TR_DATUM);tft.setTextColor(UI_COL_PRIMARY,UI_COL_BG);
            tft.drawString(m.rows[0].value,124,ry,1);}}
    else{int y=m.big[0]?UI_ROWS_Y_BIG:UI_ROWS_Y;
        for(unsigned i=0;i<m.n_rows&&i<3;i++,y+=UI_ROW_PITCH){
            tft.setTextDatum(TL_DATUM);tft.setTextColor(UI_COL_MUTED,UI_COL_BG);
            tft.drawString(m.rows[i].label,6,y,2);
            tft.setTextDatum(TR_DATUM);tft.setTextColor(UI_COL_PRIMARY,UI_COL_BG);
            tft.drawString(m.rows[i].value,124,y,2);}}
    tft.drawFastHLine(4,UI_RULE_BOTTOM,120,UI_COL_RULE);
    tft.setTextDatum(BL_DATUM);tft.setTextColor(UI_COL_MUTED,UI_COL_BG);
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
    app_init(&app,&core); app.journal_ok=journal_ok;
    app_restore_state(&app); gesture_init(&gc);
    app_boot(&app,0,0); /* genesis/power-back/legend selection */
#ifdef BABB_BLE
    /* BLE radio driver owed: advertise bonjour_encode payload,
     * scan -> bonjour_seen, GATT ask -> bonjour_incoming_ask.
     * Default build has NO radio; NEARBY honestly hears none. */
#endif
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
    if(app_tick(&app,mono_ms()))draw();
    if(mono_ms()-last_draw>1000){last_draw=mono_ms();
        if(app.running||app.mode==APP_SLEEP||
           app.mode==APP_TAG_WAIT||app.mode==APP_LAP)draw();}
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
            if(n>0){app_export_done(&app);draw();}
        } else if(line.startsWith("STATUS")){
            print_status();
        } else if(line.startsWith("FORMAT-JOURNAL CONFIRM")){
            if(bjf_format(&journal)==0){
                journal_ok=1; replay_overflow=0;
                babb_init(&core,boot_id,bjf_storage(&journal));
                app_init(&app,&core); app.journal_ok=journal_ok; draw();
            }
            print_status();
        }
    }
    delay(2);
}
