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
}
#include "storage_nvs.h"
static TFT_eSPI tft;
static babb_core core; static babb_app app; static gesture_classifier gc;
static int wall_minute=-1; static char date_str[24]="", time_str[16]="";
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
    const char *ov = app.mode==APP_REST_SELECT ? "REST? L=rest R=BREAK"
                   : app.mode==APP_LOCKED ? "locked both-hold" : 0;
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
    uint32_t boot=(uint32_t)esp_random();
    babb_init(&core,boot,storage_nvs_open());
    app_init(&app,&core); gesture_init(&gc);
    draw();
}
void loop(){
    static int lvl[2]={1,1}; gesture g;
    int pins[2]={0,47};
    for(int b=0;b<2;b++){ int l=digitalRead(pins[b]);
        if(l!=lvl[b]){ lvl[b]=l; gesture_edge(&gc,b,l==LOW,mono_ms()); } }
    while(gesture_poll(&gc,mono_ms(),&g)){ app_gesture(&app,&g); draw(); }
    /* USB anchor/export stub: host sends "ANCHOR <minute> <date> <time>"
     * or "EXPORT" over serial. Physical possession = authority for now. */
    if(Serial.available()){
        String line=Serial.readStringUntil('\n');
        if(line.startsWith("ANCHOR ")){
            int m; char d[24],t[16];
            if(sscanf(line.c_str(),"ANCHOR %d %23s %15s",&m,d,t)==3){
                wall_minute=m; strncpy(date_str,d,sizeof date_str-1);
                strncpy(time_str,t,sizeof time_str-1);
                app_usb_anchor(&app,mono_ms(),mono_ms(),m); draw();
            }
        } else if(line.startsWith("EXPORT")){
            static char buf[16384];
            int n=app_export_jsonl(&app,buf,sizeof buf);
            if(n>0) Serial.write((uint8_t*)buf,n);
        }
    }
    delay(2);
}
