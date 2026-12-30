/* Host render harness: compiles the firmware's own draw() (extracted
 * from firmware/src/main.cpp into fw_draw.inc by render.py) against a
 * 128x128 framebuffer that uses TFT_eSPI's real fonts 1, 2 and 4.
 * Reads product sources only; writes frames to argv[1]. */
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>
extern "C" {
#include "core/babb.h"
#include "port/gesture.h"
#include "port/view.h"
#include "port/app.h"
#include "port/grid.h"
#include "port/ui.h"
#include "port/flash_journal.h"
#include "port/font_smooth.h"
#include "port/bonjour.h"
}
#define PROGMEM
#include "Fonts/glcdfont.c"
#include "Fonts/Font16.h"
#include "Fonts/Font32rle.h"

#define TFT_BLACK 0
enum { TL_DATUM, TR_DATUM, MC_DATUM, BL_DATUM };
struct Box { int x, y, w, h; std::string s; };

struct TFT_eSPI {
    uint16_t fb[128 * 128]; std::vector<Box> boxes;
    int datum = TL_DATUM; uint16_t fg = 0xFFFF, bg = 0;
    void drawPixel(int x, int y, uint16_t c) { if (x >= 0 && x < 128 && y >= 0 && y < 128) fb[y * 128 + x] = c; }
    void fillScreen(uint16_t c) { for (auto &p : fb) p = c; boxes.clear(); }
    void fillRect(int x, int y, int w, int h, uint16_t c) { for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) drawPixel(x + i, y + j, c); }
    void drawFastHLine(int x, int y, int w, uint16_t c) { fillRect(x, y, w, 1, c); }
    void fillCircle(int cx, int cy, int r, uint16_t c) { for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r) drawPixel(cx + x, cy + y, c); }
    void drawCircle(int cx, int cy, int r, uint16_t c) { for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) { int d = x * x + y * y; if (d <= r * r + r && d > r * r - r) drawPixel(cx + x, cy + y, c); } }
    void drawBitmap(int x, int y, const uint8_t *b, int w, int h, uint16_t c) { int bw = (w + 7) / 8; for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (b[j * bw + i / 8] & (128 >> (i & 7))) drawPixel(x + i, y + j, c); }
    void setTextDatum(int d) { datum = d; }
    void setTextColor(uint16_t f, uint16_t b) { fg = f; bg = b; }
    static int cw(unsigned c, int font) { if (c < 32 || c > 127) c = '?'; return font == 1 ? 6 : font == 2 ? widtbl_f16[c - 32] : widtbl_f32[c - 32]; }
    int ch(int x, int y, unsigned c, int font) {
        if (c < 32 || c > 127) c = '?';
        int w = cw(c, font);
        if (font == 1) {
            for (int i = 0; i < 6; i++) { uint8_t col = i < 5 ? ::font[c * 5 + i] : 0; for (int j = 0; j < 8; j++) drawPixel(x + i, y + j, (col >> j) & 1 ? fg : bg); }
        } else if (font == 2) {
            const unsigned char *d = chrtbl_f16[c - 32]; int bytes = (w + 6) / 8;
            fillRect(x, y, w, 16, bg);
            for (int j = 0; j < 16; j++) for (int i = 0; i < w && i < bytes * 8; i++) if (d[bytes * j + i / 8] & (128 >> (i & 7))) drawPixel(x + i, y + j, fg);
        } else {
            const unsigned char *d = chrtbl_f32[c - 32]; int n = 0, total = w * 26;
            while (n < total) { uint8_t b = *d++; int run = (b & 0x7F) + 1; uint16_t col = b & 0x80 ? fg : bg;
                while (run-- && n < total) { drawPixel(x + n % w, y + n / w, col); n++; } }
        }
        return w;
    }
    void drawString(const char *s, int x, int y, int font) {
        int w = 0; for (const char *p = s; *p; p++) w += cw((unsigned char)*p, font);
        int h = font == 1 ? 8 : font == 2 ? 16 : 26;
        if (datum == TR_DATUM) x -= w;
        if (datum == MC_DATUM) { x -= w / 2; y -= h / 2; }
        if (datum == BL_DATUM) y -= h;
        if (w) boxes.push_back({x, y, w, h, s});
        for (const char *p = s; *p; p++) x += ch(x, y, (unsigned char)*p, font);
    }
};

static TFT_eSPI tft;
static babb_core core; static babb_app app;
static babb_journal_flash journal; static int journal_ok = 1;
static uint64_t now_ms = 1000;
static uint64_t mono_ms() { return now_ms; }
#define bjf_free(j) (100000u)
#include "fw_draw.inc"

static std::string outdir; static FILE *manifest; static int frame_no = 0;
static int stub_ok(void *, uint32_t, uint64_t, uint32_t) { return 0; }
static int mark_ok(void *, const babb_mark *) { return 0; }
/* 2026-12-29 09:00 local (UTC-5) as epoch minutes. */
static const uint32_t WALL = (uint32_t)(1798552800UL / 60);

static void save(const char *group, const std::string &title, const std::string &note) {
    char path[512]; snprintf(path, sizeof path, "%s/f%03d.ppm", outdir.c_str(), ++frame_no);
    FILE *f = fopen(path, "wb"); fprintf(f, "P6\n128 128\n255\n");
    for (auto c : tft.fb) { int r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
        unsigned char px[3] = {(unsigned char)(r << 3 | r >> 2), (unsigned char)(g << 2 | g >> 4), (unsigned char)(b << 3 | b >> 2)};
        fwrite(px, 1, 3, f); }
    fclose(f);
    std::string issues;
    auto &B = tft.boxes;
    for (size_t i = 0; i < B.size(); i++) {
        if (B[i].x < 0 || B[i].x + B[i].w > 128) issues += "clipped '" + B[i].s + "'; ";
        for (size_t j = i + 1; j < B.size(); j++)
            if (B[i].x < B[j].x + B[j].w && B[j].x < B[i].x + B[i].w && B[i].y < B[j].y + B[j].h && B[j].y < B[i].y + B[i].h)
                issues += "'" + B[i].s + "' overlaps '" + B[j].s + "'; ";
    }
    fprintf(manifest, "%s\t%d\t%s\t%s\t%s\n", group, frame_no, title.c_str(), note.c_str(), issues.c_str());
}

static void fresh(bool anchored) {
    babb_storage st = {0, stub_ok, mark_ok};
    babb_init(&core, 1, st); app_init(&app, &core); app.journal_ok = 1; now_ms = 1000;
    if (anchored) app_usb_anchor(&app, now_ms, now_ms, WALL, -300);
}
static void press(gesture_kind k, uint64_t after_ms) {
    gesture g; memset(&g, 0, sizeof g); now_ms += after_ms;
    g.kind = k; g.tick_occ = now_ms; g.tick_commit = now_ms; app_gesture(&app, &g);
}
static void wait_ms(uint64_t ms) { now_ms += ms; app_tick(&app, now_ms); }
static void shot(const char *flow, const std::string &act) { draw(); save(flow, act, ""); }
/* Move the list cursor with real R1 presses until the item matches. */
static void seek(const char *item) {
    for (unsigned i = 0; i < app.list.n; i++) { if (!strcmp(app.list.items[app.list.cursor], item)) return; press(G_R1, 200); }
}
static void pick(const char *item) { seek(item); press(G_RHOLD, 500); }

static void seed_day() {
    fresh(true);
    press(G_L1, 60000); press(G_BOTH1, 2000); press(G_RHOLD, 500); pick("G-07");
    press(G_L2, 3600000);          /* learn */
    press(G_LHOLD, 1200000);       /* teach */
    press(G_R2, 600000);           /* related */
    press(G_L1, 900000);           /* back to work */
    wait_ms(40000);
    wait_ms(1800000);
}

static void flows() {
    const char *f;
    f = "1 Punch, then tag it";
    fresh(true); wait_ms(5000); shot(f, "home, clock set");
    press(G_L1, 5000); shot(f, "L: WORK punched, tag window");
    press(G_BOTH1, 3000); shot(f, "both: menu opens on CODE");
    press(G_RHOLD, 800); shot(f, "R-hold: code list");
    seek("G-07"); shot(f, "R x n: move to G-07");
    press(G_RHOLD, 500); shot(f, "R-hold: tagged, back to clock");

    f = "2 Lap, pause, held, resume";
    press(G_L1, 1500000); shot(f, "L: lap (1.5 s face)");
    wait_ms(2000); shot(f, "auto: tag window");
    wait_ms(31000); shot(f, "auto: counting");
    press(G_R1, 600000); shot(f, "R: paused, held");
    press(G_BOTH1, 3000); shot(f, "both: cursor lands on CODE; HELD is scrolled off above");
    press(G_RHOLD, 500); shot(f, "R-hold: code list, not the held offers");
    press(G_RHOLD, 500); shot(f, "R-hold: picks none; still held");

    f = "3 Rest and break";
    press(G_RHOLD, 600000); shot(f, "R-hold: REST or BREAK?");
    press(G_R1, 1000); shot(f, "R: BREAK, choose span");
    press(G_RHOLD, 800); wait_ms(720000); shot(f, "R-hold: break, 12 min in");
    wait_ms(1500000); shot(f, "break past its span");

    f = "4 Totals";
    seed_day(); shot(f, "counting after a morning");
    press(G_BOTH1, 1000); shot(f, "both: menu");
    pick("TOTALS"); shot(f, "TOTALS: pick a view");
    pick("TODAY"); shot(f, "TODAY");
    press(G_BOTH1, 800); pick("BY CODE"); shot(f, "both, then BY CODE");
    press(G_BOTH1, 800); pick("COMBO"); shot(f, "COMBO");
    press(G_BOTH1, 800); pick("THIS WEEK"); shot(f, "THIS WEEK");

    f = "5 Fix a code (correction)";
    press(G_BOTH1, 800); press(G_BOTH1, 800); pick("TODAY"); shot(f, "menu > TODAY history");
    press(G_R1, 300); shot(f, "R: next row");
    press(G_RHOLD, 500); shot(f, "R-hold: pick correct code");

    f = "6 Add a missed punch";
    fresh(true); press(G_BOTH1, 8 * 3600000ULL); pick("ADD REPORTED"); shot(f, "kind");
    press(G_RHOLD, 500); shot(f, "code");
    pick("G-07"); shot(f, "day");
    press(G_RHOLD, 500); shot(f, "hour");
    press(G_RHOLD, 500); shot(f, "minute");
    press(G_RHOLD, 500); shot(f, "length");
    press(G_RHOLD, 500); shot(f, "confirm and save");

    f = "7 New code wheel";
    fresh(true); press(G_BOTH1, 1000); pick("CODE"); pick("new..."); shot(f, "new...: wheel");
    press(G_R1, 300); press(G_R1, 300); shot(f, "R: spin");
    press(G_RHOLD, 500); shot(f, "R-hold: add character");

    f = "8 Close and reopen the day";
    seed_day(); press(G_BOTH_HOLD, 1000); shot(f, "both-hold: close?");
    press(G_RHOLD, 1000); shot(f, "R-hold: closed, locked");
    press(G_BOTH_HOLD, 2000); shot(f, "both-hold: reopened");

    f = "9 Sleep, day menu, help";
    app.sleeping = 1; app.mode = APP_SLEEP; shot(f, "idle 60 s: sleep");
    fresh(true); press(G_BOTH1, 1000); pick("DAY"); shot(f, "DAY layer");
    pick("EXPORT"); shot(f, "EXPORT");
    press(G_BOTH1, 500); press(G_BOTH1, 500); pick("HELP"); shot(f, "HELP layer");
    pick("LEGEND"); shot(f, "LEGEND");
    press(G_BOTH1, 500); pick("GESTURES"); shot(f, "GESTURES");
    fresh(false); shot(f, "boot without clock");
    app.mode = APP_START; shot(f, "start screen");
}

static const char *path_for(int f) {
    if (f == UI_FACE_MENU) return "HOME>MENU";
    if (f == UI_FACE_PICK_CODE) return "MENU>CODE";
    if (f >= UI_FACE_TOTALS_TODAY && f <= UI_FACE_TOTALS_COMBO) return "TOTALS>VIEW";
    if (f == UI_FACE_MASTER_PICK) return "MENU>TOTALS";
    if (f >= UI_FACE_MASTER_ALL && f <= UI_FACE_MASTER_MONTH) return "TOTALS>VIEW";
    if (f == UI_FACE_NEARBY_LIST) return "MENU>NEARBY";
    return "HOME";
}

static void catalog() {
    for (int n = 1; n <= UI_FACE_COUNT; n++) {
        ui_face face = (ui_face)n;
        seed_day();
        static ui_context ctx; static char db[24], tb[16];
        app_ui_context(&app, now_ms, 1, 0, &ctx, db, tb);
        ctx.path = path_for(n);
        if (face == UI_FACE_HOME_NO_CLOCK) { ctx.anchored = 0; ctx.time_str = 0; ctx.now_wall_epoch_min = 0; }
        if (face == UI_FACE_REST || face == UI_FACE_BREAK) { ctx.rest_elapsed_ms = 12 * 60000; ctx.rest_set_min = 30; }
        if (face == UI_FACE_BREAK_OVER) { ctx.rest_elapsed_ms = 36 * 60000; ctx.rest_set_min = 30; }
        if (face == UI_FACE_TAG_WAITING) ctx.tag_wait_left_ms = 22000;
        if (face == UI_FACE_NEW_CODE) { ctx.wheel_code = "G-"; ctx.wheel_char = '0'; }
        if (face == UI_FACE_ADD_ENTRY) { ctx.entry_reported = 1; ctx.entry_step = "SAVE"; ctx.entry_when = "TODAY 08:00"; ctx.entry_len = "60 MIN"; ctx.entry_note = ""; }
        static ui_model m; ui_build(face, &core, &ctx, 0, &m);
        render_model(m, face);
        const char *note = (n == UI_FACE_START_AUTO || n == UI_FACE_MAKE_LOG || n == UI_FACE_NEARBY_LOOKING || n == UI_FACE_NEARBY_ASK)
            ? "built only, no path to it"
            : (n >= UI_FACE_NEARBY_LIST && n <= UI_FACE_NEARBY_GRANTED) ? "needs BLE radio (not built)" : "";
        char title[64]; snprintf(title, sizeof title, "%02d %s", n, m.state);
        save("catalog", title, note);
    }
}

int main(int argc, char **argv) {
    outdir = argv[1];
    manifest = fopen((outdir + "/manifest.tsv").c_str(), "w");
    catalog(); flows();
    fclose(manifest);
    printf("%d frames\n", frame_no);
}
