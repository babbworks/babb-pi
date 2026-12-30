/* Prototype: the plain screens over the real log, on the T-QT Pro. Buttons left
 * GPIO0, right GPIO47; backlight GPIO10, on when LOW (Setup211). */
#include <Arduino.h>
#include <Preferences.h>
#include <TFT_eSPI.h>
#include <esp_timer.h>
#include <sys/time.h>
#include "storage_flash.h"
extern "C" {
#include "logbook.h"
#include "stamp.h"
#include "name.h"
#include "menu.h"
#include "records.h"
#include "fix.h"
#include "watch.h"
#include "map.h"
}

/* For testing: the screen does not sleep or lock itself. */
#define SCREEN_STAYS_ON 1
#define DARK_MS 15000u
#define OPENING_DARK_MS 60000u
#define HOLD_MS 60000u
#define DONE_MS 3000u /* how long the full pair shows after punching out */
#define FIX_MS 60000u /* longer to read a correction before it is saved */
#define ASK_MS 60000u /* a question stays lit this long, then waits in the dark */
#define SNOOZE_MS 600000u /* before asking again after it was waved away */
#define STAGE_MS 900u  /* each frame of the creation stays this long */
#define DOT_Y 24

static TFT_eSPI tft;
static TFT_eSprite fb(&tft);
static babb_journal_flash journal;
static logbook *book; /* about 1 MB, so it lives in PSRAM */
#define lg (*book)
static uint32_t boot_fold_ms;
static plain_buttons btn;
static name_entry nm;
static enum { M_INTRO, M_NAME, M_TERMS, M_SIGN, M_LOG } mode;
static int page; /* which of in, is, may, to is being read */
static menu mn;
static fixing fx;
static map_sheet sheet;  /* what a hold has opened */
/* How a second shows. BEAT and NONE redraw twice a second; the rest move
 * smoothly and redraw twenty times a second. */
enum { P_BEAT, P_SWELL, P_BAND, P_COLON, P_TIP, P_DOT, P_OFF, P_COUNT };
static const char *const PULSE_NAME[] = {"ICON BEAT", "ICON SWELL", "RING", "COLON",
                                         "TIP", "DOT", "NONE"};
static int pulse = P_BEAT;
/* How the face carries the kind and the band. */
enum { L_EDGE, L_EDGES, L_DIGITS, L_SKY24, L_SKY12, L_SOLID, L_COUNT };
static const char *const LOOK_NAME[] = {"LEFT EDGE", "BOTH EDGES", "DIGITS", "SKY 24", "SKY 12", "SOLID"};
/* The FACE menu: which list is open (0 none), and the row under the cursor. */
enum { PICK_NONE, PICK_ROOT, PICK_LOOK, PICK_PULSE, PICK_SET, PICK_AFTER };
static int picking, pick_at;
static uint32_t frames; /* moving-face redraws since power-up, for bench work */
static int look;
static uint32_t preview_until; /* a serial preview holds the screen this long */
static int fix_from_home; /* FIX was reached from a hold: leave to the dots */
static int asking;       /* "still in?" is up */
static int still_min = 120; /* serial S<n> changes it until restart */
static uint64_t snooze_until;
static int64_t rang_for = -1; /* the pause whose rest end has been shown */
static int show_rest, show_break; /* serial: to draw a rest without writing it */
static const char *note_word = "NOT SAVED"; /* shown while failed_at */
static lb_record recs[LB_MAX_RECORDS];
static uint32_t last_input, done_at, failed_at;
/* The zone travels with the device clock: both survive a reset, not power loss. */
#define ZONE_SET 0x7a6f6e65u
RTC_NOINIT_ATTR static uint32_t zone_set;
RTC_NOINIT_ATTR static int zone_min;
static int lit = 1;
static const uint16_t BLUE_ = 0x445F, PURPLE_ = 0xBB3F, TAB_ = 0x39E7, GREEN_ = 0x564F;
static const uint16_t AMBER_ = 0xFD20; /* rest counting down; blue is LEARN */
static const char *const KIND_TAB[] = {"WORK", "TEACH", "LEARN", "RELATED", "TRAVEL"};

static uint64_t uptime_ms() { return esp_timer_get_time() / 1000; }
static void backlight(int on) { lit = on; digitalWrite(TFT_BL, on ? LOW : HIGH); }

/* ---- shapes and letters ---- */

static void disc(int x, int y, int size, uint16_t c) {
    float r = size / 2.0f;
    for (int row = 0; row < size; row++) {
        float dy = row + 0.5f - r;
        int in = (int)lroundf(r - sqrtf(r * r - dy * dy));
        fb.drawFastHLine(x + in, y + row, size - 2 * in, c);
    }
}
static void circle(int cx, int cy, int size, int width) {
    disc(cx - size / 2, cy - size / 2, size, TFT_WHITE);
    if (width) disc(cx - size / 2 + width, cy - size / 2 + width, size - 2 * width, TFT_BLACK);
}

static const uint8_t FONT[][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30}, {14,17,16,16,16,17,14},
    {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17}, {31,4,4,4,4,4,31},
    {7,2,2,2,2,18,12},      {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,25,21,19,19,17}, {14,17,17,17,17,17,14},
    {30,17,17,30,16,16,16}, {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},   {31,4,4,4,4,4,4},       {17,17,17,17,17,17,14},
    {17,17,17,17,17,10,4},  {17,17,17,21,21,27,17}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},     {31,1,2,4,8,16,31},
    /* 0-9 : - */
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},      {14,17,1,6,8,16,31},
    {30,1,1,14,1,1,30},     {2,6,10,18,31,2,2},     {31,16,30,1,1,17,14},
    {6,8,16,30,17,17,14},   {31,1,2,4,8,8,8},       {14,17,17,14,17,17,14},
    {14,17,17,15,1,2,12},   {0,4,4,0,4,4,0},        {0,0,0,14,0,0,0},
    {0,4,4,31,4,4,0},        {14,17,1,2,4,0,4},      {1,1,2,4,8,16,16}};

static void bits(int x, int y, const uint8_t *rows, int cols, uint16_t c) {
    for (int row = 0; row < 7; row++)
        for (int col = 0; col < cols; col++)
            if (rows[row] & (1 << (cols - 1 - col))) fb.fillRect(x + col * 2, y + row * 2, 2, 2, c);
}
static void letter(int x, int y, char ch, uint16_t c) {
    int at = ch >= 'A' && ch <= 'Z' ? ch - 'A' : ch >= '0' && ch <= '9' ? 26 + ch - '0'
             : ch == ':' ? 36 : ch == '-' ? 37 : ch == '+' ? 38 : ch == '?' ? 39
             : ch == '/' ? 40 : -1;
    if (at >= 0) bits(x, y, FONT[at], 5, c);
}
static void text(int x, int y, const char *t) {
    for (int i = 0; t[i]; i++) letter(x + i * 12, y, t[i], TFT_WHITE);
}
static void centred(int y, const char *t) { text(64 - ((int)strlen(t) * 12 - 2) / 2, y, t); }
/* The top line: letters drawn closer when it would not fit. */
static void head(const char *t) {
    int n = (int)strlen(t), pitch = n > 10 ? 11 : 12;
    for (int i = 0; i < n; i++) letter(64 - (n * pitch - (pitch - 10)) / 2 + i * pitch, 4, t[i], TFT_WHITE);
}
/* A title is not a choice: it sits on its own ground, in heavy letters. */
static const uint16_t TITLE_ = 0x1969;
static void title(const char *t) {
    fb.fillRect(0, 0, 128, 20, TITLE_);
    int x = 64 - ((int)strlen(t) * 12 - 2) / 2;
    text(x, 3, t);
    text(x + 1, 3, t);
}
static void note(const char *word) { note_word = word; failed_at = millis() | 1; }
static void tab(const char *word, int right) {
    int w = (int)strlen(word) * 12 - 2 + 8, x = right ? 128 - w : 0;
    fb.fillRect(x, 106, w, 22, TAB_);
    text(x + 4, 110, word);
}
static void show() { fb.pushSprite(0, 0); }

/* ---- the creation, one mark to ready ----
 * Frames 1-11 are how STREAM unfolds (the same for every log, nothing is
 * written). From 12 on, a frame appears only once its entry is in the journal. */

static void centred(int y, const char *t);

static void dot(int x, int y, int r, uint16_t c) { disc(x - r, y - r, 2 * r + 1, c); }
static void ring(int r, int w) { circle(64, 54, 2 * r, w); }

/* Position c sits at column c%16, row c/16. With both M and D set a position
 * cannot be started directly (spec 2.8): drawn dim. */
static void grid(int cols, int rows) {
    int x0 = 64 - cols * 4, y0 = 54 - rows * 4;
    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++) {
            int pos = r * 16 + c, dim = cols == 16 && (pos & 16) && (pos & 1);
            dot(x0 + c * 8 + 4, y0 + r * 8 + 4, 2, dim ? TAB_ : TFT_WHITE);
        }
}

static void frame(int n) {
    static const char *const WORD[17][2] = {
        {"", ""}, {"MARK", ""}, {"CALL", ""}, {"CROSS", ""}, {"RE-ENTER", ""},
        {"IN", ""}, {"IN IS", "MAY TO"}, {"REVERSE", ""}, {"SELF", "OTHER"},
        {"POSSIBLE", ""}, {"SUBSTANCE", ""}, {"WORLD", ""}, {"GENESIS", ""},
        {"DEVICE", ""}, {"TERMS", ""}, {"CLOCK", ""}, {"", ""}};
    static const uint8_t COLS[] = {1, 4, 8, 16, 16, 16, 16}, ROWS_[] = {1, 1, 1, 1, 2, 4, 8};
    fb.fillSprite(TFT_BLACK);
    if (n == 1) dot(64, 54, 6, TFT_WHITE);
    else if (n == 2) { fb.fillRect(63, 14, 3, 80, TFT_WHITE); dot(40, 54, 9, TFT_WHITE); }
    else if (n == 3) {
        ring(34, 4); dot(64, 54, 6, TFT_WHITE);
        dot(108, 54, 3, TFT_WHITE); dot(100, 54, 4, TFT_WHITE); dot(90, 54, 5, TFT_WHITE);
    } else if (n == 4 || n == 13) {
        ring(44, 3); ring(28, 3); ring(14, 3); dot(64, 54, 4, TFT_WHITE);
    } else if (n >= 5 && n <= 11) grid(COLS[n - 5], ROWS_[n - 5]);
    else if (n == 12) {
        grid(16, 8);
        fb.drawRect(0, 22, 9, 9, BLUE_); fb.drawRect(1, 23, 7, 7, BLUE_); /* position 0 */
        centred(3, lb_owner(&lg));
    } else if (n == 14) grid(4, 1);
    else if (n == 15) {
        fb.fillTriangle(64, 20, 30, 54, 98, 54, TFT_WHITE);
        fb.fillTriangle(64, 88, 30, 54, 98, 54, TFT_WHITE);
        fb.fillTriangle(64, 27, 37, 54, 91, 54, TFT_BLACK);
        fb.fillTriangle(64, 81, 37, 54, 91, 54, TFT_BLACK);
        dot(64, 54, 5, TFT_WHITE);
    } else if (n == 16) { circle(32, 54, 64, 7); circle(96, 54, 64, 7); }
    if (WORD[n][1][0]) { centred(94, WORD[n][0]); centred(111, WORD[n][1]); }
    else centred(108, WORD[n][0]);
    show();
}

static int skipping;
static int pressed() { return digitalRead(0) == LOW || digitalRead(47) == LOW; }
static void released() { while (pressed()) delay(10); delay(30); }

/* Show a frame for a while; any new press skips the rest of the pictures
 * (never the writing). */
static void play(int n, uint32_t ms) {
    if (skipping) return;
    frame(n);
    for (uint32_t from = millis(); millis() - from < ms; delay(5))
        if (pressed()) { skipping = 1; return; }
}

/* ---- screens ---- */

static const uint16_t DIM_ = 0x8410; /* the record, and waiting: behind the clock */
static void stamp_at(int x, int y, int64_t ms, uint16_t ink = TFT_WHITE) {
    int m = lb_clock(&lg, ms);
    char t[6] = "--:--";
    if (m >= 0) snprintf(t, sizeof t, "%02d:%02d", m / 60 % 24, m % 60);
    for (int i = 0; t[i]; i++) letter(x + i * 12, y, t[i], ink);
}
static void stamp(int x, int64_t ms) { stamp_at(x, 90, ms); }

static void end_dot(int x, int filled, int told) {
    circle(x + 32, DOT_Y + 32, 64, filled && !told ? 0 : 7);
    if (filled && told) disc(x + 19, DOT_Y + 19, 26, TFT_WHITE);
}

static void wedge(int cx, int cy, plain_kind k, int u, int tint = -1) {
    static const int W[4] = {1, 3, 5, 7}, H[4] = {1, 2, 2, 2};
    int y = cy - 7 * u / 2;
    uint16_t plain_ink = tint >= 0 ? (uint16_t)tint : TFT_WHITE;
    if (k == K_RELATED) { /* a hollow ring */
        int d = 7 * u - 1;
        disc(cx - d / 2, cy - d / 2, d, plain_ink);
        disc(cx - d / 2 + 2 * u, cy - d / 2 + 2 * u, d - 4 * u, TFT_BLACK);
        return;
    }
    if (k == K_TRAVEL) { /* a wedge pointing on */
        fb.fillTriangle(cx - 3 * u, y, cx - 3 * u, y + 7 * u - 1, cx + 4 * u - 1, cy, plain_ink);
        return;
    }
    for (int i = 0; i < 4; i++) {
        int r = k == K_LEARN ? 3 - i : i;
        fb.fillRect(cx - W[r] * u / 2, y, W[r] * u, H[r] * u,
                    tint >= 0 ? (uint16_t)tint : k == K_LEARN ? BLUE_ : PURPLE_);
        y += H[r] * u;
    }
}

static int rest_minutes() { return show_rest ? show_rest : watch_rest_minutes(&lg); }

/* The paused ring is the rest: amber is what is left of the stated length. */
static void rest_ring(float left, uint16_t ink) {
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            float dx = x - 31.5f, dy = y - 31.5f, d = sqrtf(dx * dx + dy * dy);
            if (d > 32 || d < 25) continue;
            float turn = atan2f(dx, -dy) / 6.2831853f;
            if (turn < 0) turn += 1;
            fb.drawPixel(64 + x, DOT_Y + y, turn >= 1 - left ? ink : TAB_);
        }
}

static int on_break() { return show_break || watch_is_break(&lg); }

static void kind_badge(plain_kind k, int moving);
static void paused_head() {
    char t[14], v[8];
    int64_t gone = (int64_t)uptime_ms() - lg.p.pause_ms;
    int span = rest_minutes();
    const char *word = on_break() ? "BREAK" : "REST";
    int over = span && gone >= span * 60000ll;
    int ringed = span || on_break(); /* the ring's colour says which it is */
    if (LB_UNKNOWN(lg.p.pause_ms)) return;
    int sec = gone < 0 ? 0 : (int)(gone / 1000);
    if (sec < 6000) snprintf(v, sizeof v, "%02d:%02d", sec / 60, sec % 60);
    else snprintf(v, sizeof v, "%dM", sec / 60);
    /* with a length, the ring shows how far along; the line says when to be back */
    int back = span ? lb_clock(&lg, lg.p.pause_ms + span * 60000ll) : -1;
    if (over) snprintf(t, sizeof t, "%s OVER", word);
    else if (back >= 0) snprintf(t, sizeof t, "TO %02d:%02d", back / 60, back % 60);
    else if (ringed) snprintf(t, sizeof t, "%s", v);
    else snprintf(t, sizeof t, sec < 6000 ? "%s %s" : "%s %s", word, v);
    if (span) {
        float left = 1 - (float)gone / (span * 60000.0f);
        rest_ring(left < 0 ? 0 : left, on_break() ? GREEN_ : AMBER_);
    } else if (on_break()) rest_ring(1, GREEN_); /* a break shows at a glance */
    else rest_ring(1, DIM_);                     /* waiting, no length said */
    if (failed_at || sheet.open) return;
    if (!over && back >= 0) text(23, 4, t); /* clear of the kind icon */
    else head(t);
    if (ringed && !over && !asking) kind_badge(lg.p.kind, 1);
}

/* ---- what a hold opens ---- */

static void item_name(char *t, size_t cap, map_item it) {
    switch (it.op) {
    case OP_KIND: snprintf(t, cap, "%s", KIND_TAB[it.kind]); break;
    case OP_QUICK_REST: snprintf(t, cap, "REST %u", it.minutes); break;
    case OP_QUICK_BREAK: snprintf(t, cap, "BREAK %u", it.minutes); break;
    case OP_RESUME_AS: snprintf(t, cap, "TO %s", KIND_TAB[it.kind]); break;
    case OP_PAUSE_LONG: case OP_REST_LONG: snprintf(t, cap, "HOW LONG"); break;
    case OP_PAUSE_BREAK: case OP_BREAK: snprintf(t, cap, "BREAK"); break;
    case OP_FIX_START: snprintf(t, cap, "FIX START"); break;
    case OP_TODAY: snprintf(t, cap, "TODAY"); break;
    case OP_LIST: snprintf(t, cap, "LIST"); break;
    case OP_LOCK: snprintf(t, cap, "LOCK"); break;
    default: snprintf(t, cap, "EARLIER"); break;
    }
}

/* Acts above the bar, places to go below it; four rows show at a time. */
static void draw_sheet_list() {
    title(lg.p.state == ST_OUT ? "KIND" : lg.p.state == ST_IN ? "PAUSE" : "RESUME");
    int first = sheet.at > 3 ? sheet.at - 3 : 0, y = 22;
    for (int i = first; i < sheet.n && i < first + 4; i++) {
        char t[12];
        if (i == sheet.acts) { fb.fillRect(8, y + 1, 112, 2, TFT_WHITE); y += 4; }
        if (i == sheet.at) fb.fillRect(0, y, 128, 20, TAB_);
        item_name(t, sizeof t, sheet.items[i]);
        centred(y + 3, t);
        if (sheet.items[i].op == OP_KIND) {
            if (sheet.items[i].kind == K_WORK) disc(5, y + 3, 13, TFT_WHITE);
            else wedge(11, y + 10, (plain_kind)sheet.items[i].kind, 2);
        }
        y += 20;
    }
    if (first + 4 < sheet.n) fb.fillTriangle(56, 111, 72, 111, 64, 120, TFT_WHITE);
    tab("OK", 0); tab("NEXT", 1);
}

static void draw();

/* For three seconds after an entry: what was written, as STREAM names it, and
 * its two header bytes as Braille cells. */
#define STAMP_MS 3000u
static stamp_t stamps[2];
static int stamp_count, stamp_show;
static uint32_t stamp_since;
static size_t stamped; /* entries already looked at */

static void cell(int x, uint8_t byte) {
    for (int n = 0; n < 8; n++) { /* dot n+1 is bit n: 1 2 3 and 7 left, 4 5 6 and 8 right */
        int col = n == 3 || n == 4 || n == 5 || n == 7;
        int row = n < 6 ? n % 3 : 3;
        if (byte & (1 << n)) fb.fillRect(x + col * 5, 1 + row * 5, 4, 4, TFT_WHITE);
        else fb.fillRect(x + col * 5 + 1, 2 + row * 5, 2, 2, TAB_);
    }
}

static void draw_stamp() {
    const stamp_t &s = stamps[stamp_show];
    fb.fillRect(0, 0, 128, 22, TFT_BLACK);
    for (int i = 0; s.verb[i]; i++) letter(i * 11, 4, s.verb[i], TFT_WHITE);
    cell(106, s.b1);
    cell(119, s.b2);
}

static void stamp_tick(int home) {
    if (home && lg.core.n_marks != stamped) {
        int n = stamp_of(&lg, stamped, stamps);
        stamped = lg.core.n_marks;
        if (n > 0) { stamp_count = n; stamp_show = 0; stamp_since = millis(); draw(); }
    }
    if (!stamp_count) return;
    uint32_t gone = millis() - stamp_since;
    if (gone >= STAMP_MS) { stamp_count = 0; draw(); }
    else if (stamp_count == 2 && !stamp_show && gone >= STAMP_MS / 2) { stamp_show = 1; draw(); }
}

static void face_save();
static void face(int started, int start_told, int ended, int end_told);
static int pick_count() {
    switch (picking) {
    case PICK_LOOK: return L_COUNT;
    case PICK_PULSE: return P_COUNT;
    case PICK_SET: return 1; /* more settings join this list */
    default: return 2;
    }
}

/* A short list under a title; `in_use` marks the choice now held, or -1. */
static void draw_choices(const char *head_, const char *const *word, int n, int in_use) {
    title(head_);
    for (int i = 0, y = 22; i < n; i++, y += 20) {
        if (i == pick_at) fb.fillRect(0, y, 128, 20, TAB_);
        if (i == in_use) fb.fillRect(0, y + 2, 3, 16, TFT_WHITE);
        centred(y + 3, word[i]);
    }
    tab("OK", 0); tab("NEXT", 1);
}

/* Show the face as it would be, ticking, with the choice named below. */
static void draw_preview() {
    int was_look = look, was_pulse = pulse, was_state = lg.p.state;
    int now = picking == PICK_LOOK ? look : pulse;
    if (picking == PICK_LOOK) look = pick_at;
    else pulse = pick_at;
    lg.p.state = ST_IN;
    face(1, 0, 0, 0);
    kind_badge(lg.p.kind, 1);
    const char *name = picking == PICK_LOOK ? LOOK_NAME[look] : PULSE_NAME[pulse];
    if (pick_at == now) fb.fillRect(0, 89, 3, 16, TFT_WHITE); /* in use */
    centred(90, name);
    lg.p.state = (plain_state)was_state;
    look = was_look;
    pulse = was_pulse;
    tab("OK", 0); tab("NEXT", 1);
}

static void ui_save();

static void draw_picker() {
    static const char *const FACES[] = {"LOOK", "PULSE"};
    static const char *const SETS[] = {"AFTER OUT"};
    static const char *const AFTER[] = {"WORK", "SAME KIND"};
    if (picking == PICK_ROOT) draw_choices("FACE", FACES, 2, -1);
    else if (picking == PICK_SET) draw_choices("SETTINGS", SETS, 1, -1);
    else if (picking == PICK_AFTER) draw_choices("AFTER OUT", AFTER, 2, lg.p.keep_kind);
    else draw_preview();
}

static void pick_press(plain_event ev) {
    if (ev == EV_B) pick_at = (pick_at + 1) % pick_count();
    else if (ev == EV_HOLD_A || ev == EV_HOLD_B) { /* back a step */
        int was = picking;
        picking = was == PICK_AFTER ? PICK_SET
                  : was == PICK_LOOK || was == PICK_PULSE ? PICK_ROOT : PICK_NONE;
        pick_at = was == PICK_PULSE;
    } else if (ev != EV_A) picking = PICK_NONE;
    else if (picking == PICK_ROOT) {
        picking = pick_at ? PICK_PULSE : PICK_LOOK;
        pick_at = picking == PICK_LOOK ? look : pulse;
    } else if (picking == PICK_SET) {
        picking = PICK_AFTER;
        pick_at = lg.p.keep_kind;
    } else {
        if (picking == PICK_AFTER) {
            lg.p.keep_kind = pick_at;
            plain_offer(&lg.p);
            ui_save();
        } else {
            if (picking == PICK_LOOK) look = pick_at;
            else pulse = pick_at;
            face_save();
        }
        picking = PICK_NONE;
    }
}

/* The value being chosen, said on the top line. */
static void value_head() {
    char t[14];
    int v = sheet.value;
    switch (sheet.items[sheet.at].op) {
    case OP_PAUSE_LONG: case OP_REST_LONG: snprintf(t, sizeof t, "REST %d", v); break;
    case OP_PAUSE_AGO: snprintf(t, sizeof t, "PAUSE -%d", v); break;
    default:
        if (v) snprintf(t, sizeof t, "-%d MIN", v); else snprintf(t, sizeof t, "AT PAUSE");
    }
    head(t);
}

/* ---- the clock face: now in the circles, your record in their fill ---- */

static int last_tz();

/* Local wall time from the device clock; 0 if it has not been set. */
static int32_t pose = -1; /* a preview's time, in half seconds of the day */
static int wall(int *h, int *m, int *s, float *frac) {
    if (pose >= 0) {
        *h = pose / 7200 % 24; *m = pose / 120 % 60; *s = pose / 2 % 60;
        *frac = pose % 2 ? 0.75f : 0.25f;
        return 1;
    }
    struct timeval tv;
    gettimeofday(&tv, NULL);
    if (tv.tv_sec < 1700000000) return 0;
    long t = (long)tv.tv_sec + (zone_set == ZONE_SET ? zone_min : last_tz()) * 60L;
    *h = (int)(t / 3600 % 24); *m = (int)(t / 60 % 60); *s = (int)(t % 60);
    *frac = tv.tv_usec / 1000000.0f;
    return 1;
}

/* The top line while out: the day, then month/year hard against the right. */
static void date_head() {
    static const char *const DAY[] = {"SUN", "MON", "TUES", "WED", "THUR", "FRI", "SAT"};
    struct timeval tv;
    gettimeofday(&tv, NULL);
    if (tv.tv_sec < 1700000000) return; /* no clock: say nothing */
    time_t t = tv.tv_sec + (zone_set == ZONE_SET ? zone_min : last_tz()) * 60L;
    struct tm d;
    gmtime_r(&t, &d);
    char when[8];
    snprintf(when, sizeof when, "%02d/%02d", d.tm_mon + 1, d.tm_year % 100);
    int x = 128 - ((int)strlen(when) * 12 - 2);
    int left = x - 8 - ((int)strlen(DAY[d.tm_wday]) * 12 - 2);
    fb.fillRect(left, 2, 128 - left, 18, TFT_BLACK);
    text(left, 4, DAY[d.tm_wday]);
    text(x, 4, when);
}

/* HYPOTHETICAL: a made-up shift at 14:00 every day, to judge the layout. The
 * device holds no schedule. Under the left circle when it is, under the right how
 * long until then. */
static const int SHIFT_AT = 14 * 60;
static void next_shift() {
    int h, m, s;
    float frac;
    if (!wall(&h, &m, &s, &frac)) return;
    int left = (SHIFT_AT - (h * 60 + m) + 1440) % 1440;
    char at[8], to[8];
    snprintf(at, sizeof at, "%02d:%02d", SHIFT_AT / 60, SHIFT_AT % 60);
    snprintf(to, sizeof to, "%dH%02d", left / 60, left % 60);
    for (int i = 0; at[i]; i++) letter(1 + i * 12, 90, at[i], DIM_);
    for (int i = 0, x = 127 - ((int)strlen(to) * 12 - 2); to[i]; i++) letter(x + i * 12, 90, to[i], DIM_);
}

static uint16_t shade(uint16_t c, float level) {
    int r = (int)((c >> 11) * level), g = (int)(((c >> 5) & 63) * level), b = (int)((c & 31) * level);
    return (uint16_t)(r << 11 | g << 5 | b);
}

/* How the screen behaves is a device setting too; neither is a log entry. */
static void ui_load() {
    Preferences prefs;
    if (!prefs.begin("ui", true)) return;
    lg.p.keep_kind = prefs.getUChar("keep", 0) != 0;
    prefs.end();
}
static void ui_save() {
    Preferences prefs;
    if (!prefs.begin("ui", false)) return;
    prefs.putUChar("keep", (uint8_t)lg.p.keep_kind);
    prefs.end();
}

/* The choice of face is a device setting; it is not written to the log. */
static void face_load() {
    Preferences prefs;
    if (!prefs.begin("face", true)) return;
    look = prefs.getUChar("look", L_EDGE) % L_COUNT;
    pulse = prefs.getUChar("pulse", P_BEAT) % P_COUNT;
    prefs.end();
}
static void face_save() {
    Preferences prefs;
    if (!prefs.begin("face", false)) return;
    prefs.putUChar("look", (uint8_t)look);
    prefs.putUChar("pulse", (uint8_t)pulse);
    prefs.end();
}

/* Changes whenever the moving face needs drawing again. */
static uint32_t face_tick() {
    int shown = picking == PICK_PULSE ? pick_at : pulse;
    if (shown != P_BEAT && shown != P_OFF) return millis() / 50;
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint32_t)tv.tv_sec * 2 + (tv.tv_usec >= 500000);
}

/* The right circle's band fills over the minute, a step a second. */
static void minute_ring(int second, float inner, uint16_t lit_colour) {
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            float dx = x - 31.5f, dy = y - 31.5f, d = sqrtf(dx * dx + dy * dy);
            if (d > 32 || d < inner) continue;
            float turn = atan2f(dx, -dy) / 6.2831853f;
            if (turn < 0) turn += 1;
            fb.drawPixel(64 + x, DOT_Y + y, turn * 60 < second ? lit_colour : TAB_);
        }
}

static void digits(int cx, int n, uint16_t ink) {
    for (int i = 0; i < 2; i++) {
        const uint8_t *g = FONT[26 + (i ? n % 10 : n / 10)];
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (g[row] & (16 >> col)) fb.fillRect(cx - 22 + i * 24 + col * 4, DOT_Y + 18 + row * 4, 4, 4, ink);
    }
}

/* ---- the sky band: a SIMULATED day of weather, to judge the look ---- */

enum { SKY_NIGHT, SKY_SUN, SKY_CLOUD, SKY_RAIN };
static const uint8_t SKY_DAY[24] = {
    0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 2, 1, 1, 2, 0, 0, 0, 0};

static uint16_t blend(uint16_t a, uint16_t b, float t) {
    int r = (int)((a >> 11) * (1 - t) + (b >> 11) * t);
    int g = (int)(((a >> 5) & 63) * (1 - t) + ((b >> 5) & 63) * t);
    int c = (int)((a & 31) * (1 - t) + (b & 31) * t);
    return (uint16_t)(r << 11 | g << 5 | c);
}

/* Colour of the sky at an hour (fractional); rain is hatched. */
static uint16_t sky(float hour, int x, int y) {
    static const uint16_t C[4] = {0x2A2F, 0xFEA0, 0x8410, 0x6B6D};
    int a = (int)hour % 24, b = (a + 1) % 24;
    float t = hour - (int)hour;
    if (SKY_DAY[t < 0.5f ? a : b] == SKY_RAIN && ((x + y) % 5) < 2) return BLUE_;
    return blend(C[SKY_DAY[a]], C[SKY_DAY[b]], t);
}

/* 24: midnight at the top, the whole day. 12: the next twelve hours on a dial. */
static void sky_band(int x0, int span, float now, float swell) {
    for (int y = 0; y < 64; y++)
        for (int x = 0; x < 64; x++) {
            float dx = x - 31.5f, dy = y - 31.5f, d = sqrtf(dx * dx + dy * dy);
            if (d > 32 || d < 26) continue;
            float turn = atan2f(dx, -dy) / 6.2831853f;
            if (turn < 0) turn += 1;
            float hour = turn * span;
            if (span == 12) hour = fmodf(now + fmodf(hour - now + 24, 12), 24);
            fb.drawPixel(x0 + x, DOT_Y + y, sky(hour, x, y));
        }
    float a = fmodf(now, span) / span * 6.2831853f; /* you are here */
    int r = 3 + (int)(swell * 1.6f);
    int cx = x0 + 32 + (int)(29 * sinf(a)), cy = DOT_Y + 32 - (int)(29 * cosf(a));
    disc(cx - r - 1, cy - r - 1, 2 * r + 3, TFT_BLACK);
    disc(cx - r, cy - r, 2 * r + 1, TFT_WHITE);
}

/* One circle of the face: the band and what is inside it are separate, so the
 * band can carry colour and breathe while the record holds steady. */
static void face_dot(int x, int filled, int told, uint16_t band, uint16_t fill, float level) {
    int cx = x + 32, cy = DOT_Y + 32;
    if (look == L_SOLID) {
        if (!filled) {
            disc(x, DOT_Y, 64, shade(band, level));
            disc(x + 7, DOT_Y + 7, 50, TFT_BLACK);
            return;
        }
        if (level < 1) {
            disc(x, DOT_Y, 64, shade(fill, level));
            disc(x + 4, DOT_Y + 4, 56, TFT_BLACK);
            disc(x + 6, DOT_Y + 6, 52, fill);
        } else disc(x, DOT_Y, 64, fill);
    } else {
        disc(x, DOT_Y, 64, shade(band, level));
        disc(x + 5, DOT_Y + 5, 54, TFT_BLACK);
        if (filled) disc(x + 6, DOT_Y + 6, 52, fill);
    }
    if (filled && told) disc(cx - 3, cy + 18, 7, TFT_BLACK); /* said, then confirmed */
}

/* The kind, small at the top left: a white dot for work, else its wedge.
 * With an ICON pulse it also keeps the seconds. */
static void kind_badge(plain_kind k, int moving) {
    float level = 1;
    int h, m, s;
    float frac = 0;
    if (moving && wall(&h, &m, &s, &frac)) {
        if (pulse == P_BEAT) level = frac < 0.5f ? 1 : 0.35f;
        if (pulse == P_SWELL) level = 1 - 0.65f * (0.5f - 0.5f * cosf(frac * 6.2831853f));
    }
    if (k == K_WORK) disc(2, 5, 13, shade(TFT_WHITE, level));
    else wedge(8, 11, k, 2, shade(k == K_TEACH ? PURPLE_ : k == K_LEARN ? BLUE_ : TFT_WHITE, level));
}

static void face(int started, int start_told, int ended, int end_told) {
    int h = 0, m = 0, s = 0;
    float frac = 0;
    int known = wall(&h, &m, &s, &frac);
    plain &p = lg.p;
    uint16_t ink = p.kind == K_TEACH ? PURPLE_ : p.kind == K_LEARN ? BLUE_ : TFT_WHITE;
    float swell = 0.5f - 0.5f * cosf(frac * 6.2831853f); /* 0 to 1 and back each second */
    int ticking = known && !ended;
    int sky_look = look == L_SKY24 || look == L_SKY12;
    int by_digits = look == L_DIGITS || sky_look; /* the kind is in the numbers */
    uint16_t left = look == L_EDGE || look == L_EDGES || look == L_SOLID ? ink : TFT_WHITE;
    uint16_t right = look == L_EDGES ? ink : TFT_WHITE;
    uint16_t fill = look == L_SOLID ? ink : TFT_WHITE;
    face_dot(0, started, start_told, left, fill,
             ticking && !sky_look && pulse == P_BAND ? 1 - 0.65f * swell : 1);
    face_dot(64, ended, end_told, right, fill, 1);
    if (sky_look && known)
        sky_band(0, look == L_SKY24 ? 24 : 12, h + m / 60.0f, ticking && pulse == P_BAND ? swell : 0.3f);
    if (!known) {
        if (p.kind != K_WORK && !started) wedge(32, DOT_Y + 32, p.kind, 5);
        return;
    }
    float inner = look == L_SOLID ? 25 : 27;
    if (ticking && p.state != ST_PAUSED) {
        minute_ring(s, inner, right);
        if (pulse == P_TIP) { /* a bead at the head of the minute */
            float a = s / 60.0f * 6.2831853f;
            int r = 3 + (int)(2 * swell);
            disc(96 + (int)(28 * sinf(a)) - r, DOT_Y + 32 - (int)(28 * cosf(a)) - r, 2 * r + 1, TFT_WHITE);
        }
    }
    uint16_t on_fill = by_digits && ink != TFT_WHITE ? ink : TFT_BLACK;
    uint16_t on_black = by_digits ? ink : TFT_WHITE;
    digits(32, h, started ? on_fill : on_black);
    digits(96, m, ended ? on_fill : on_black);
    if (ticking && pulse == P_COLON) { /* in the hollows where the circles meet */
        uint16_t c = shade(TFT_WHITE, 1 - 0.8f * swell);
        disc(61, DOT_Y + 2, 7, c);
        disc(61, DOT_Y + 55, 7, c);
    }
    if (ticking && pulse == P_DOT) {
        int r = 2 + (int)(3 * swell);
        disc(64 - r, 11 - r, 2 * r + 1, TFT_WHITE); /* a top line, if any, is drawn over it */
    }
}

static void draw_log() {
    plain &p = lg.p;
    if (p.held) return;
    if (sheet.open && !sheet.choosing) { draw_sheet_list(); return; }
    int done = done_at != 0, open = p.state != ST_OUT, started = done || open;
    int64_t start_ms = p.start_ms, end_ms = p.end_ms;
    int start_told = p.start_told, end_told = p.end_told, ended = done;
    if (sheet.open) { /* draw the record as it would read */
        int op = sheet.items[sheet.at].op;
        int64_t back = (int64_t)sheet.value * 60000;
        if (op == OP_OUT_AGO) {
            ended = 1; end_told = 1;
            end_ms = sheet.value ? (int64_t)uptime_ms() - back : p.pause_ms;
        } else if (op == OP_IN_AGO) {
            start_ms = (int64_t)uptime_ms() - back;
            started = start_told = 1;
        }
    }
    face(started, start_told, ended, end_told);
    if (!failed_at && !asking && !sheet.open && (p.state != ST_PAUSED || ended)) {
        kind_badge(p.kind, !ended);
        if (p.state == ST_IN && !ended) { /* the space beside it names the record */
            fb.fillRect(20, 2, (int)strlen(KIND_TAB[p.kind]) * 12 + 2, 18, TFT_BLACK);
            text(22, 4, KIND_TAB[p.kind]);
        }
        if (p.state == ST_OUT && !stamp_count) date_head();
    }
    if (started) stamp_at(1, 90, start_ms, DIM_);
    if (ended) stamp_at(69, 90, end_ms, DIM_);
    if (p.state == ST_OUT && !started && !ended && !asking && !sheet.open) next_shift();
    if (failed_at) head(note_word);
    if (p.state == ST_PAUSED && !ended) {
        stamp_at(69, 90, p.pause_ms, DIM_);
        paused_head();
    }
    if (stamp_count && !sheet.open && !failed_at && !asking) draw_stamp();
    if (sheet.open) {
        value_head();
        tab("OK", 0); tab("MORE", 1);
    } else if (asking) {
        head("STILL IN?");
        tab("YES", 0); tab("NO", 1);
    } else if (p.state == ST_PAUSED) {
        tab("RESUME", 0); tab("OUT", 1);
    } else if (p.state == ST_IN) {
        tab("PAUSE", 0); tab("OUT", 1);
    } else if (!done) {
        tab("IN", 0); tab(KIND_TAB[p.kind], 1);
    }
}

/* Field on top, then A-Z, delete and tick in four rows of seven. */
static void draw_name() {
    static const uint8_t DEL[7] = {8, 24, 63, 127, 63, 24, 8};
    static const uint8_t TICK[7] = {0, 3, 6, 76, 120, 48, 0};
    for (int i = 0; i < NAME_MAX_LEN; i++) {
        int x = 22 + i * 12;
        if (i < nm.len) letter(x, 2, nm.text[i], TFT_WHITE);
        fb.fillRect(x, 18, 10, 2, i == nm.len ? TFT_WHITE : TAB_);
    }
    for (int i = 0; i < NAME_CELLS; i++) {
        int x = 1 + i % NAME_COLS * 18, y = 23 + i / NAME_COLS * 20;
        uint16_t ink = TFT_WHITE;
        if (i == nm.at) { fb.fillRect(x, y, 18, 20, TFT_WHITE); ink = TFT_BLACK; }
        if (i == NAME_DEL) bits(x + 2, y + 3, DEL, 7, ink);
        else if (i == NAME_DONE) bits(x + 2, y + 3, TICK, 7, ink);
        else letter(x + 4, y + 3, (char)('A' + i), ink);
    }
    tab("PICK", 0); tab("NEXT", 1);
}

static const char *const GROUP[] = {"", "IN", "IS", "MAY", "TO"};

static void draw_words(int pg, const char *owner);

/* What is about to be signed, a relation to a page. Nothing is filled in
 * that is not shown here. */
static void draw_words(int pg, const char *owner) {
    static const char *const LINES[5][5] = {
        {0},
        {"", "OWN", "RECORD", "DEVICE", "TQT"},
        {"WORK", "TEACH", "LEARN", "IN HOURS", ""},
        {"ME", "ALL ACTS", "NO END", "DATE", ""},
        {"OWN TIME", "SERVES", "SLOW HOLD", "REVIEW", "YEARLY"}};
    title(GROUP[pg]);
    for (int i = 0; i < 5; i++)
        centred(24 + i * 16, pg == G_IN && i == 0 ? owner : LINES[pg][i]);
}

static void draw_terms() {
    draw_words(page, nm.text);
    tab("OK", 0); tab("BACK", 1);
}

/* ---- the menu: reads the log, writes nothing ---- */

static void small_pair(int x, int y, int size, int left, int left_told, int right, int right_told) {
    for (int i = 0; i < 2; i++) {
        int cx = x + i * size + size / 2, cy = y + size / 2;
        int filled = i ? right : left, told = i ? right_told : left_told;
        circle(cx, cy, size, filled && !told ? 0 : size / 6 + 1);
        if (filled && told) disc(cx - size / 6, cy - size / 6, size / 3, TFT_WHITE);
    }
}

static void duration(char *t, size_t cap, int64_t ms) {
    if (ms < 0) snprintf(t, cap, "-:--");
    else snprintf(t, cap, "%d:%02d", (int)(ms / 3600000), (int)(ms / 60000 % 60));
}

/* The newest-first index of records passing the filter; returns how many. */
static int filtered(int *which) {
    int n = lb_records(&lg, recs, LB_MAX_RECORDS, uptime_ms()), rows = 0;
    for (int i = n - 1; i >= 0; i--)
        if ((mn.filter == F_OPEN) == (recs[i].open != 0)) which[rows++] = i;
    return rows;
}

static void draw_ring() {
    static const uint8_t ICON[I_COUNT][7] = {
        {3, 3, 27, 27, 123, 123, 123},       /* today: bars */
        {108, 108, 0, 108, 108, 0, 108},     /* list: pairs */
        {127, 65, 65, 73, 65, 65, 127},      /* log: the genesis square */
        {28, 34, 34, 127, 119, 119, 127},    /* lock */
        {28, 34, 73, 93, 73, 34, 28},        /* face */
        {24, 127, 24, 0, 6, 127, 6},         /* settings */
        {8, 24, 63, 127, 63, 24, 8}};        /* back */
    static const char *const WORD[I_COUNT] = {"TODAY", "LIST", "LOG", "LOCK", "FACE", "SETUP", "BACK"};
    for (int row = 0; row < 7; row++)
        for (int col = 0; col < 7; col++)
            if (ICON[mn.item][row] & (64 >> col)) fb.fillRect(22 + col * 12, 9 + row * 12, 12, 12, TFT_WHITE);
    tab(WORD[mn.item], 0); tab("NEXT", 1);
}

/* One line of TODAY: its mark, then how long. Up to three go in one column,
 * more in two, with the letters drawn closer. */
static void today_cell(int at, int cells, int what, int64_t ms) {
    char s[12];
    int two = cells > 3;
    int x = two ? (at % 2) * 64 : 8, y = 56 + (two ? at / 2 : at) * 16;
    if (y > 88) return;
    int cx = x + (two ? 7 : 12);
    if (what == K_COUNT) { /* breaks */
        fb.fillRect(cx - 7, y + 2, 4, 10, GREEN_); fb.fillRect(cx + 2, y + 2, 4, 10, GREEN_);
    } else if (what > K_COUNT) small_pair(x, y + 1, two ? 6 : 12, 1, 1, 1, 1);
    else wedge(cx, y + 7, (plain_kind)what, two ? 1 : 2);
    duration(s, sizeof s, ms);
    for (int i = 0; s[i]; i++)
        letter(two ? x + 14 + i * 10 : 40 + i * 12, y, s[i], TFT_WHITE);
}

static void draw_today() {
    lb_totals t;
    char s[12] = "-:--";
    int known = lb_today(&lg, &t, uptime_ms());
    int64_t all = 0;
    for (int k = 0; k < K_COUNT; k++) all += t.ms[k];
    title(t.unplaced ? "AT LEAST" : "TODAY"); /* some time cannot be placed */
    if (known) duration(s, sizeof s, all);
    int w = (int)strlen(s) * 24 - 4, x = 64 - w / 2; /* twice the size */
    for (int i = 0; s[i]; i++)
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++) {
                const uint8_t *g = FONT[s[i] == ':' ? 36 : s[i] == '-' ? 37 : 26 + s[i] - '0'];
                if (g[row] & (16 >> col)) fb.fillRect(x + i * 24 + col * 4, 24 + row * 4, 4, 4, TFT_WHITE);
            }
    int cells = 0, at = 0;
    for (int k = K_TEACH; k < K_COUNT; k++) cells += t.ms[k] != 0;
    cells += (t.break_ms != 0) + (t.told_ms != 0); /* breaks are not in the total */
    for (int k = K_TEACH; k < K_COUNT; k++)
        if (t.ms[k]) today_cell(at++, cells, k, t.ms[k]);
    if (t.break_ms) today_cell(at++, cells, K_COUNT, t.break_ms);
    if (t.told_ms) today_cell(at++, cells, K_COUNT + 1, t.told_ms);
    tab("BACK", 0); tab("LIST", 1);
}

static void draw_list() {
    static int which[LB_MAX_RECORDS];
    int rows = filtered(which);
    if (mn.cursor == 0) fb.fillRect(30, 0, 68, 21, TAB_);
    small_pair(46, 1, 18, 1, 0, mn.filter == F_DONE, 0);
    fb.drawFastHLine(0, 22, 128, TAB_);
    int first = mn.cursor > LIST_ROWS ? mn.cursor - LIST_ROWS : 0;
    for (int n = 0; n < LIST_ROWS && first + n < rows; n++) {
        const lb_record &r = recs[which[first + n]];
        int y = 27 + n * 26;
        if (mn.cursor == first + n + 1) fb.fillRect(0, y - 3, 128, 24, TAB_);
        small_pair(2, y, 18, 1, r.start_told, !r.open, r.end_told);
        if (r.paused) { fb.fillRect(25, y + 4, 2, 10, TFT_WHITE); fb.fillRect(29, y + 4, 2, 10, TFT_WHITE); }
        stamp_at(46, y + 2, r.start_ms);
        if (r.kind != K_WORK) wedge(117, y + 9, (plain_kind)r.kind, 2);
    }
    if (!rows) centred(54, "NONE");
    tab(mn.cursor ? "OPEN" : "SHOW", 0); tab("DOWN", 1);
}

static void draw_record() {
    static int which[LB_MAX_RECORDS];
    int rows = filtered(which);
    if (mn.cursor < 1 || mn.cursor > rows) return;
    const lb_record &r = recs[which[mn.cursor - 1]];
    char s[12];
    duration(s, sizeof s, r.worked_ms);
    centred(4, s);
    end_dot(0, 1, r.start_told);
    end_dot(64, !r.open, r.end_told);
    if (r.kind != K_WORK) { /* the ringed core fills the dot: the kind moves up */
        if (r.start_told) wedge(10, 10, (plain_kind)r.kind, 2);
        else wedge(32, DOT_Y + 32, (plain_kind)r.kind, 5);
    }
    stamp(1, r.start_ms);
    if (!r.open) stamp(69, r.end_ms);
    tab("FIX", 0); tab("NEXT", 1);
}

/* ---- correcting a record: what, the new value, then was and now ---- */

static const char *const FIELD[] = {"START", "END", "KIND"};

static void big_stamp(int y, int64_t ms) {
    int m = lb_clock(&lg, ms);
    char s[6] = "--:--";
    if (m >= 0) snprintf(s, sizeof s, "%02d:%02d", m / 60 % 24, m % 60);
    for (int i = 0; s[i]; i++)
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++) {
                const uint8_t *g = FONT[s[i] == ':' ? 36 : s[i] == '-' ? 37 : 26 + s[i] - '0'];
                if (g[row] & (16 >> col)) fb.fillRect(6 + i * 24 + col * 4, y + row * 4, 4, 4, TFT_WHITE);
            }
}

static void draw_fix() {
    lb_record r;
    int64_t now = uptime_ms();
    if (!fix_record(&lg, fx.key, &r, now)) return;
    int time = fx.field != FX_KIND;
    int64_t was = fx.field == FX_END ? r.end_ms : r.start_ms;
    int64_t is = was + (int64_t)fx.value * 60000;
    if (fx.stage == FIX_WHAT) {
        char name[12];
        snprintf(name, sizeof name, "FIX %s", FIELD[fx.field]);
        title(name);
        end_dot(0, 1, r.start_told);
        end_dot(64, !r.open, r.end_told);
        stamp(1, r.start_ms);
        if (!r.open) stamp(69, r.end_ms);
        if (time) fb.drawRect(fx.field == FX_START ? 0 : 66, 87, 61, 19, BLUE_); /* the time in question */
        else wedge(64, DOT_Y + 32, (plain_kind)r.kind, 5);
        tab("TAKE", 0); tab("NEXT", 1);
        return;
    }
    title(fx.failed ? "NOT SAVED" : FIELD[fx.field]);
    char s[16], d[12];
    if (fx.stage == FIX_VALUE) {
        if (time) {
            big_stamp(36, is);
            snprintf(s, sizeof s, "%c%d MIN", fx.value < 0 ? '-' : '+', fx.value < 0 ? -fx.value : fx.value);
        } else {
            wedge(64, 50, (plain_kind)fx.value, 6);
            snprintf(s, sizeof s, "%s", KIND_TAB[fx.value]);
        }
        centred(76, s);
        tab("OK", 0); tab("MORE", 1);
        return;
    }
    if (time) {
        text(4, 26, "WAS"); stamp_at(64, 26, was);
        text(4, 48, "NOW"); stamp_at(64, 48, is);
        fb.drawRect(1, 45, 126, 20, BLUE_);
        duration(d, sizeof d, fix_worked(&lg, fx.key, fx.field, fx.value, now));
        snprintf(s, sizeof s, "TIME %s", d);
        centred(76, s);
    } else {
        snprintf(s, sizeof s, "WAS %s", KIND_TAB[r.kind]);
        centred(30, s);
        snprintf(s, sizeof s, "NOW %s", KIND_TAB[fx.value]);
        centred(56, s);
        fb.drawRect(1, 53, 126, 20, BLUE_);
    }
    tab("SAVE", 0); tab("NO", 1);
}

/* Entries still to come: the table or the flash, whichever is nearer full. */
static unsigned room() {
    unsigned table = (unsigned)(BABB_MAX_MARKS - lg.core.n_marks), flash = bjf_capacity_marks(&journal);
    return table < flash ? table : flash;
}
#define LOW_ROOM 1400u /* about a tenth of the journal */

static void draw_about() {
    if (mn.page == 0) {
        title("LOG OF");
        circle(64, 56, 60, 6);
        centred(49, lb_owner(&lg));
    } else if (mn.page == 1) {
        char s[12];
        title("ENTRIES");
        snprintf(s, sizeof s, "%d", (int)lg.core.n_marks);
        centred(28, s);
        centred(56, "ROOM");
        snprintf(s, sizeof s, "%u", room());
        centred(80, s);
    } else draw_words(mn.page - 1, lb_owner(&lg));
    tab("BACK", 0); tab("NEXT", 1);
}

static void draw_menu() {
    if (mn.v == V_RING) draw_ring();
    else if (mn.v == V_TODAY) draw_today();
    else if (mn.v == V_LIST) draw_list();
    else if (mn.v == V_RECORD) draw_record();
    else if (mn.v == V_FIX) draw_fix();
    else draw_about();
}

static void draw() {
    fb.fillSprite(TFT_BLACK);
    if (mode == M_INTRO) { circle(64, 52, 14, 0); tab("START", 0); }
    else if (mode == M_NAME) draw_name();
    else if (mode == M_TERMS) draw_terms();
    else if (mode == M_SIGN) {
        centred(3, nm.text);
        circle(64, 44, 14, 0);
        centred(66, "HOLD BOTH"); centred(84, "TO SIGN");
        tab("BACK", 1);
    } else if (picking) draw_picker();
    else if (mn.v != V_HOME) draw_menu();
    else draw_log();
    show();
}

/* ---- writing ---- */

/* Build a log of n entries in memory only and time reading it. Nothing is
 * written; the real log is not touched. */
static void bench(unsigned n) {
    logbook *b = (logbook *)ps_calloc(1, sizeof(logbook));
    if (!b) { Serial.println("BENCH no memory"); return; }
    babb_storage none = {};
    lb_init(b, 100000, none);
    uint32_t seq = 1, inst = 1;
    for (uint32_t boot = 1; b->core.n_marks + 9 <= n && b->core.n_marks + 9 <= BABB_MAX_MARKS; boot++) {
        for (int i = 0; i < 9; i++) { /* a power-up: one anchor, four stretches */
            babb_mark m = {};
            m.seq = seq++; m.boot_id = boot;
            m.phase = !i ? BABB_ANCHOR : i % 2 ? BABB_BEGIN : BABB_END;
            m.stratum = BABB_ENACTED;
            m.tick_occ = i * 600000ull;
            if (!i) m.wall_epoch_min = 29000000 + boot * 90;
            else m.instance = inst + (i - 1) / 2;
            babb_replay_mark(&b->core, &m);
        }
        inst += 4;
    }
    uint32_t t0 = millis();
    lb_fold(b);
    uint32_t fold = millis() - t0;
    t0 = millis();
    int rows = lb_records(b, recs, LB_MAX_RECORDS, uptime_ms());
    Serial.printf("BENCH entries=%u fold_ms=%lu list_ms=%lu rows=%d\n", (unsigned)b->core.n_marks,
                  (unsigned long)fold, (unsigned long)(millis() - t0), rows);
    free(b);
}

static void report(size_t from) {
    if (lg.core.n_marks > from && room() < LOW_ROOM) note("LOG LOW");
    for (size_t i = from; i < lg.core.n_marks; i++) {
        const babb_mark *m = &lg.core.marks[i];
        Serial.printf("MARK seq=%lu boot=%lu phase=%u stratum=%u cls=%u tick=%llu min=%u wall=%lu inst=%lu cite=%lu '%s'\n",
                      (unsigned long)m->seq, (unsigned long)m->boot_id, m->phase, m->stratum,
                      m->cls, (unsigned long long)m->tick_occ, m->provided_min,
                      (unsigned long)m->wall_epoch_min, (unsigned long)m->instance,
                      (unsigned long)m->cite, m->assoc);
    }
}

static int last_tz() {
    for (size_t i = lg.core.n_marks; i-- > 0;)
        if (lg.core.marks[i].phase == BABB_ANCHOR) return lg.core.marks[i].tz_offset_min;
    return 0;
}

/* The device clock survives a reset; if it is set, anchor this boot to it. */
static void anchor_from_clock() {
    int tz = zone_set == ZONE_SET ? zone_min : last_tz();
    struct timeval tv;
    gettimeofday(&tv, NULL);
    if (tv.tv_sec < 1700000000) return;
    size_t from = lg.core.n_marks;
    lb_anchor(&lg, (uint32_t)(tv.tv_sec / 60), tz, uptime_ms(),
              (uint32_t)(tv.tv_sec % 60) * 1000 + tv.tv_usec / 1000);
    report(from);
}

/* Carry the opening from wherever the log stands to ready. */
static int anchored() {
    for (size_t i = 0; i < lg.core.n_marks; i++)
        if (lg.core.marks[i].phase == BABB_ANCHOR) return 1;
    return 0;
}

/* Carry the opening from wherever the log stands to ready. */
static void open_log() {
    mode = M_LOG;
    released(); /* the signing hold must not skip its own pictures */
    skipping = 0;
    int failed = 0;
    size_t from = lg.core.n_marks;
    for (int n = 1; n <= 11; n++) play(n, STAGE_MS);
    if (lb_stage_of(&lg) == LB_EMPTY) failed = lb_genesis(&lg, nm.text, uptime_ms());
    if (!failed) play(12, 2 * STAGE_MS);
    int device_shown = 0;
    while (!failed && lb_next_group(&lg)) {
        failed = lb_open_next(&lg, uptime_ms()) < 0;
        if (!failed && !device_shown && lb_next_group(&lg) != G_IN) {
            play(13, STAGE_MS); /* this device's board is written */
            device_shown = 1;
        }
    }
    if (!failed) {
        play(14, STAGE_MS);
        anchor_from_clock();
        if (anchored()) play(15, STAGE_MS); /* no clock, no clock frame */
        play(16, STAGE_MS);
    }
    report(from);
    if (failed) note("NOT SAVED");
    released();
    plain_buttons_init(&btn); /* a skipping press is not also a punch */
    last_input = millis();
    draw();
}

/* A destination taken from below the bar. */
static void go_to(uint8_t op) {
    menu_home(&mn);
    done_at = 0;
    if (op == OP_LOCK) lg.p.held = 1;
    else if (op == OP_TODAY) { mn.v = V_TODAY; mn.item = I_TODAY; }
    else if (op == OP_LIST) { mn.v = V_LIST; mn.item = I_LIST; mn.filter = F_DONE; }
    else if (lg.instance) {
        mn.v = V_FIX;
        fix_from_home = 1;
        fix_begin(&fx, &lg, lg.instance, uptime_ms());
    }
}

static void apply_log(plain_event ev) {
    size_t from = lg.core.n_marks;
    int wrote = 0;
    if (lb_stage_of(&lg) != LB_READY) { if (ev == EV_A) open_log(); return; }
    if (mn.v == V_FIX && ev != EV_BOTH) {
        if (fix_press(&fx, &lg, ev, uptime_ms()) != FIX_STAY) {
            if (fix_from_home) menu_home(&mn); else mn.v = V_RECORD;
        }
        if (lg.core.n_marks != from) report(from);
        return;
    }
    if (picking) { pick_press(ev); return; }
    if (sheet.open && ev != EV_BOTH) {
        map_result res = map_press(&sheet, &lg, ev, uptime_ms());
        if (res == MAP_REFUSED) note("NOT SAVED");
        if (res == MAP_GO) go_to(sheet.items[sheet.at].op);
        if (lg.core.n_marks != from) {
            done_at = lg.p.state == ST_OUT ? millis() | 1 : 0;
            report(from);
        }
        return;
    }
    if (!lg.p.held && (mn.v != V_HOME || ev == EV_BOTH)) {
        static int which[LB_MAX_RECORDS];
        view was = mn.v;
        int took = menu_press(&mn, ev, filtered(which));
        if (took == 1) lg.p.held = 1;
        if (took == 2) { picking = PICK_ROOT; pick_at = 0; }
        if (took == 3) { picking = PICK_SET; pick_at = 0; }
        if (was == V_RECORD && mn.v == V_FIX)
            fix_from_home = 0, fix_begin(&fx, &lg, recs[which[mn.cursor - 1]].key, uptime_ms());
        done_at = 0;
        return;
    }
    if (asking && ev != EV_BOTH) {
        asking = 0;
        snooze_until = uptime_ms() + SNOOZE_MS;
        if (ev == EV_A) {
            wrote = watch_still_yes(&lg, uptime_ms());
            if (!wrote) snooze_until = 0;
        } else if (ev == EV_B) map_open(&sheet, &lg, EV_HOLD_B, uptime_ms()); /* out, earlier */
    } else if (ev == EV_HOLD_A || ev == EV_HOLD_B) {
        if (!lg.p.held) {
            done_at = 0;
            if (!map_open(&sheet, &lg, ev, uptime_ms())) note("NOTHING YET");
        }
    } else wrote = lb_press(&lg, ev, uptime_ms());

    if (wrote < 0) note("NOT SAVED");
    if (lg.core.n_marks != from) {
        done_at = lg.p.state == ST_OUT ? millis() | 1 : 0;
        report(from);
    } else if (ev == EV_B || ev == EV_BOTH) done_at = 0;
    if (!done_at) plain_offer(&lg.p);
}

static void apply(plain_event ev) {
    if (ev == EV_NONE) return;
    last_input = millis();
    if (asking && !lit) { backlight(1); draw(); return; } /* first wake it: see the question */
    if (ev == EV_BOTH) { asking = 0; sheet.open = 0; }
    if (mode == M_INTRO) { if (ev == EV_A) mode = M_NAME; }
    else if (mode == M_NAME) {
        name_press(&nm, ev);
        if (nm.done) { mode = M_TERMS; page = G_IN; }
    } else if (mode == M_TERMS) {
        if (ev == EV_A) { if (page < G_TO) page++; else mode = M_SIGN; }
        else if (ev == EV_B) {
            if (page > G_IN) page--;
            else { mode = M_NAME; nm.done = 0; }
        }
    } else if (mode == M_SIGN) {
        if (ev == EV_BOTH) { open_log(); return; }
        if (ev == EV_B) { mode = M_TERMS; page = G_TO; }
    } else apply_log(ev);
    draw();
    backlight(!(mode == M_LOG && lg.p.held));
}

/* ---- serial: drive and inspect the device from a computer ---- */

static void serial_command(int c) {
    if (c == 'a') apply(EV_A);
    else if (c == 'b') apply(EV_B);
    else if (c == 'h') apply(EV_BOTH);
    else if (c == 'A') apply(EV_HOLD_A);
    else if (c == 'B') apply(EV_HOLD_B);
    else if (c == 'v') { /* v<n>: show a menu screen without pressing anything */
        menu keep = mn;
        int n = (int)Serial.parseInt();
        menu_home(&mn);
        mn.v = n <= 1 ? V_RING : n == 2 ? V_TODAY : n == 3 ? V_LIST : n == 4 ? V_RECORD : V_LOG;
        if (n == 4) mn.cursor = 1;
        if (n >= 6 && n <= 8) { /* the fix screens on the newest record; no writing */
            static int which[LB_MAX_RECORDS];
            fixing was = fx;
            mn.filter = F_DONE;
            if (filtered(which)) {
                mn.v = V_FIX;
                fix_begin(&fx, &lg, recs[which[0]].key, uptime_ms());
                if (n >= 7) fix_press(&fx, &lg, EV_A, uptime_ms());
                if (n == 8) fix_press(&fx, &lg, EV_A, uptime_ms());
            }
            draw();
            fx = was;
        } else draw();
        mn = keep;
    }
    else if (c == 'S') { /* S<minutes>: how long before "still in?", until restart */
        still_min = max(1, (int)Serial.parseInt());
        snooze_until = 0;
        Serial.printf("STILL %d\n", still_min);
    }
    else if (c == 'q') { /* q<n>: draw a timer screen without writing: 0 asks, else rest n */
        int n = (int)Serial.parseInt();
        plain keep = lg.p;
        uint32_t was = failed_at;
        if (n) {
            lg.p.state = ST_PAUSED; show_rest = n;
            lg.p.start_ms = (int64_t)uptime_ms() - 3600000;
            lg.p.pause_ms = (int64_t)uptime_ms() - n * 60000ll / 3;
        } else { lg.p.state = ST_IN; lg.p.start_ms = (int64_t)uptime_ms() - 7200000; asking = 1; }
        draw();
        lg.p = keep; show_rest = 0; asking = 0; failed_at = was;
    }
    else if (c == 'g') { /* g<list><row>: open a FACE or settings list; writes nothing */
        int n = (int)Serial.parseInt();
        picking = n / 10 == 2 ? PICK_PULSE : n / 10 == 3 ? PICK_SET
                  : n / 10 == 4 ? PICK_AFTER : PICK_LOOK;
        pick_at = n % 10 % pick_count();
        last_input = millis();
        draw();
    }
    else if (c == 'r') { /* r<n>: the menu ring at item n; writes nothing */
        int n = (int)Serial.parseInt() % I_COUNT;
        menu keep = mn;
        mn.v = V_RING; mn.item = n; draw(); mn = keep;
    }
    else if (c == 'Y') { /* Y<half seconds>: working on the sky face at that time,
                          * begun 1:12 earlier; writes nothing and sets no clock */
        int32_t at = Serial.parseInt();
        plain keep = lg.p;
        int was_look = look, was_pulse = pulse, asked = asking;
        int real = lb_clock(&lg, (int64_t)uptime_ms());
        if (real >= 0) {
            int begun = (at / 120 - 72 + 1440) % 1440;
            lg.p.start_ms = (int64_t)uptime_ms() - ((real - begun + 1440) % 1440) * 60000ll;
            lg.p.state = ST_IN; lg.p.kind = K_WORK; lg.p.held = 0; lg.p.start_told = 0;
            look = L_SKY24; pulse = P_BEAT; asking = 0; stamp_count = 0; pose = at;
            preview_until = millis() + 5000;
            draw();
            pose = -1;
        }
        lg.p = keep; look = was_look; pulse = was_pulse; asking = asked;
    }
    else if (c == 'l') look = (int)Serial.parseInt() % L_COUNT; /* face look */
    else if (c == 'z') { /* z<n>: preview a stamp; writes nothing */
        static const stamp_t SHOW[] = {
            {"RESUME", 32, 0x9E}, {"RESUME", 32, 0x5E}, {"SUSPEND", 33, 0xDE},
            {"ACT", 96, 0xDE}, {"PAUSE", 97, 0xDF}, {"SUPERSEDE", 3, 0xDE}};
        stamps[0] = SHOW[(unsigned)Serial.parseInt() % 6];
        stamp_count = 1; stamp_show = 0; stamp_since = millis(); last_input = millis(); draw();
    }
    else if (c == 'W') bench((unsigned)Serial.parseInt()); /* W<n>: time n entries */
    else if (c == 'M') /* memory and the size of the real log */
        Serial.printf("LOG entries=%u room=%u table=%u bytes=%u psram=%u free_psram=%u heap=%u boot_fold_ms=%lu\n",
                      (unsigned)lg.core.n_marks, room(), (unsigned)BABB_MAX_MARKS,
                      (unsigned)sizeof(logbook), (unsigned)ESP.getPsramSize(),
                      (unsigned)ESP.getFreePsram(), (unsigned)ESP.getFreeHeap(),
                      (unsigned long)boot_fold_ms);
    else if (c == 'e') /* what the bench needs to know */
        Serial.printf("FACE look=%d pulse=%d frames=%lu up_ms=%lu\n", look, pulse,
                      (unsigned long)frames, (unsigned long)millis());
    else if (c == 'y') { /* y<kind><0|1>: preview the face out or in; writes nothing */
        int n = (int)Serial.parseInt();
        plain keep = lg.p;
        lg.p.held = 0;
        lg.p.kind = (plain_kind)(n / 10 % K_COUNT);
        lg.p.state = n % 10 ? ST_IN : ST_OUT;
        lg.p.start_ms = (int64_t)uptime_ms() - 3600000; lg.p.start_told = 0;
        int was = asking;
        asking = 0;
        draw();
        asking = was;
        lg.p = keep;
        preview_until = millis() + 3000; /* leave it up long enough to be read */
    }
    else if (c == 'o') { /* o<n>: what a hold opens, without writing: 1 kinds, 2 pause,
                          * 3 resume, 4 out at pause, 5 a break counting down */
        int n = (int)Serial.parseInt();
        plain keep = lg.p;
        map_sheet was = sheet;
        int64_t now = (int64_t)uptime_ms();
        lg.p.held = 0;
        lg.p.state = n == 1 ? ST_OUT : n == 2 ? ST_IN : ST_PAUSED;
        lg.p.start_ms = now - 3600000; lg.p.pause_ms = now - 100000;
        lg.p.last_ms = n == 2 ? now - 600000 : lg.p.pause_ms;
        if (n == 5) { sheet.open = 0; show_rest = 5; show_break = 1; }
        else map_open(&sheet, &lg, n == 1 || n == 4 ? EV_HOLD_B : EV_HOLD_A, now);
        draw();
        lg.p = keep; sheet = was; show_rest = show_break = 0;
    }
    else if (c == 'f') frame(constrain((int)Serial.parseInt(), 1, 16)); /* to inspect */
    else if (c == 'T') { /* T<utc seconds> <minutes east of UTC> */
        struct timeval tv = {};
        tv.tv_sec = (time_t)Serial.parseInt();
        int tz = (int)Serial.parseInt();
        settimeofday(&tv, NULL);
        zone_min = tz; zone_set = ZONE_SET;
        anchor_from_clock();
        draw();
        Serial.println("CLOCK");
    } else if (c == 'm') {
        report(0);
        Serial.printf("JOURNAL marks=%u gaps=%u stage=%d owner='%s'\n", journal.marks,
                      journal.gaps, lb_stage_of(&lg), lb_owner(&lg));
        Serial.println("END");
    } else if (c == 'p') {
        Serial.printf("SCREEN lit=%d mode=%d state=%d kind=%d\n", lit, mode, lg.p.state, lg.p.kind);
        Serial.setTxTimeoutMs(1000);
        for (int y = 0; y < 128; y++) {
            char row[128 * 4 + 1];
            for (int x = 0; x < 128; x++) snprintf(row + 4 * x, 5, "%04x", fb.readPixel(x, y));
            for (size_t sent = 0, tries = 0; sent < 512 && tries < 100; tries++) {
                sent += Serial.write((const uint8_t *)row + sent, 512 - sent > 64 ? 64 : 512 - sent);
                Serial.flush();
            }
            Serial.println();
        }
        Serial.println("END");
        Serial.setTxTimeoutMs(50);
    }
}

/* ---- boot ---- */

static int max_boot(void *ctx, const babb_mark *m) {
    uint32_t *b = (uint32_t *)ctx;
    if (m->boot_id > *b) *b = m->boot_id;
    return 0;
}
static int replay(void *ctx, const babb_mark *m) {
    return babb_replay_mark(&((logbook *)ctx)->core, m);
}

void setup() {
    face_load();
    Serial.begin(115200);
    Serial.setTxTimeoutMs(50);
    pinMode(0, INPUT_PULLUP);
    pinMode(47, INPUT_PULLUP);
    pinMode(TFT_BL, OUTPUT);
    backlight(0);
    tft.init();
    tft.setRotation(2);
    tft.fillScreen(TFT_BLACK);
    fb.setAttribute(PSRAM_ENABLE, false); /* the picture stays in fast memory */
    fb.createSprite(128, 128);
    book = (logbook *)ps_calloc(1, sizeof(logbook));
    if (!book) {
        fb.fillSprite(TFT_BLACK); centred(50, "NO MEMORY"); show();
        while (true) delay(1000);
    }
    plain_buttons_init(&btn);
    backlight(1);

    int ok = storage_flash_open(&journal) == 0;
    uint32_t boot = 0;
    uint32_t began = millis();
    if (ok) bjf_replay(&journal, max_boot, &boot);
    lb_init(&lg, boot + 1, bjf_storage(&journal));
    if (ok) {
        bjf_replay(&journal, replay, &lg);
        if (lg.core.next_seq <= journal.max_seq) lg.core.next_seq = journal.max_seq + 1;
    }
    lb_fold(&lg);
    boot_fold_ms = millis() - began;

    if (!ok) {
        fb.fillSprite(TFT_BLACK); centred(50, "NO LOG"); show();
        while (true) delay(1000); /* never pretend to record */
    }
    lb_stage st = lb_stage_of(&lg);
    if (st == LB_EMPTY) { mode = M_INTRO; draw(); }
    else if (st != LB_READY) open_log(); /* finish an interrupted opening */
    else {
        mode = M_LOG;
        anchor_from_clock();
        while (lb_open_next(&lg, uptime_ms()) > 0) {} /* kinds declared since */
        stamped = lg.core.n_marks;
        ui_load();
        /* the short telling: mark, re-enter, the 128, ready */
        static const int SHORT[] = {1, 4, 11, 16};
        skipping = 0;
        for (int n : SHORT) play(n, 350);
        released();
        plain_buttons_init(&btn);
        draw();
    }
    last_input = millis();
}

void loop() {
    apply(plain_buttons_poll(&btn, digitalRead(0) == LOW, digitalRead(47) == LOW, millis()));
    while (Serial.available()) serial_command(Serial.read());
    if (mode == M_LOG && !done_at) { /* whatever replayed the log, offer what IN will record */
        plain_kind was = lg.p.kind;
        plain_offer(&lg.p);
        if (was != lg.p.kind) draw();
    }
    int home = mode == M_LOG && mn.v == V_HOME && !lg.p.held && !sheet.open;
    if (home && !asking && uptime_ms() >= snooze_until
        && watch_still_due(&lg, still_min * 60000ll, uptime_ms())) {
        asking = 1; last_input = millis(); draw(); backlight(1);
    }
    stamp_tick(home);
    if (asking && lg.p.state != ST_IN) asking = 0;
    if (lg.p.state == ST_PAUSED && home) {
        int span = watch_rest_minutes(&lg);
        if (span && lg.p.pause_ms != rang_for && (int64_t)uptime_ms() - lg.p.pause_ms >= span * 60000ll) {
            rang_for = lg.p.pause_ms; last_input = millis(); draw(); backlight(1);
        }
    }
    static uint32_t ticked; /* the face moves, so keep drawing it */
    if (mode == M_LOG && mn.v == V_HOME && picking != PICK_ROOT && !lg.p.held && lit
        && (int32_t)(millis() - preview_until) >= 0 && face_tick() != ticked) {
        ticked = face_tick();
        frames++;
        draw();
    }
    uint32_t quiet = millis() - last_input;
    if (sheet.open && quiet > DARK_MS) { sheet.open = 0; draw(); }
    if (picking && quiet > FIX_MS) { picking = PICK_NONE; draw(); }
    /* a menu left alone goes home, so a press on a dark screen is never lost in it */
    if (mn.v != V_HOME && quiet > (mn.v == V_FIX ? FIX_MS : DARK_MS)) { menu_home(&mn); draw(); }
    if (done_at && millis() - done_at > DONE_MS) { done_at = 0; plain_offer(&lg.p); draw(); }
    if (failed_at && millis() - failed_at > DONE_MS) { failed_at = 0; draw(); }
    /* only while out: punching out must stay a single press */
    if (SCREEN_STAYS_ON) { /* no auto-lock, no sleep */ }
    else if (mode == M_LOG && lg.p.state == ST_OUT && !lg.p.held && quiet > HOLD_MS) { lg.p.held = 1; draw(); backlight(0); }
    else if (lit && quiet > (asking ? ASK_MS : mn.v == V_FIX ? FIX_MS : mode == M_LOG ? DARK_MS : OPENING_DARK_MS)) backlight(0);
    delay(2);
}
