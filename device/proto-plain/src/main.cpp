/* Prototype: the plain screens over the real log, on the T-QT Pro. Buttons left
 * GPIO0, right GPIO47; backlight GPIO10, on when LOW (Setup211). */
#include <Arduino.h>
#include <TFT_eSPI.h>
#include <esp_timer.h>
#include <sys/time.h>
#include "storage_flash.h"
extern "C" {
#include "logbook.h"
#include "name.h"
#include "menu.h"
#include "records.h"
}

#define DARK_MS 15000u
#define OPENING_DARK_MS 60000u
#define HOLD_MS 60000u
#define DONE_MS 3000u /* how long the full pair shows after punching out */
#define STEP_MS 10000u /* the minutes screen gives up after this long */
#define STAGE_MS 900u  /* each frame of the creation stays this long */
#define DOT_Y 24

static TFT_eSPI tft;
static TFT_eSprite fb(&tft);
static babb_journal_flash journal;
static logbook lg;
static plain_buttons btn;
static name_entry nm;
static enum { M_INTRO, M_NAME, M_TERMS, M_SIGN, M_LOG } mode;
static int page; /* which of in, is, may, to is being read */
static menu mn;
static lb_record recs[LB_MAX_RECORDS];
static uint32_t last_input, done_at, failed_at;
/* The zone travels with the device clock: both survive a reset, not power loss. */
#define ZONE_SET 0x7a6f6e65u
RTC_NOINIT_ATTR static uint32_t zone_set;
RTC_NOINIT_ATTR static int zone_min;
static int lit = 1, telling = -1, step_at;
static const int STEPS[] = {1, 2, 5, 10, 15, 30, 45, 60, 90, 120};
#define NSTEPS (int)(sizeof STEPS / sizeof STEPS[0])
static const uint16_t BLUE_ = 0x445F, PURPLE_ = 0xBB3F, TAB_ = 0x39E7;
static const char *const KIND_TAB[] = {"WORK", "TEACH", "LEARN"};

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
    {14,17,17,15,1,2,12},   {0,4,4,0,4,4,0},        {0,0,0,14,0,0,0}};

static void bits(int x, int y, const uint8_t *rows, int cols, uint16_t c) {
    for (int row = 0; row < 7; row++)
        for (int col = 0; col < cols; col++)
            if (rows[row] & (1 << (cols - 1 - col))) fb.fillRect(x + col * 2, y + row * 2, 2, 2, c);
}
static void letter(int x, int y, char ch, uint16_t c) {
    int at = ch >= 'A' && ch <= 'Z' ? ch - 'A' : ch >= '0' && ch <= '9' ? 26 + ch - '0'
             : ch == ':' ? 36 : ch == '-' ? 37 : -1;
    if (at >= 0) bits(x, y, FONT[at], 5, c);
}
static void text(int x, int y, const char *t) {
    for (int i = 0; t[i]; i++) letter(x + i * 12, y, t[i], TFT_WHITE);
}
static void centred(int y, const char *t) { text(64 - ((int)strlen(t) * 12 - 2) / 2, y, t); }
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

static void stamp_at(int x, int y, int64_t ms) {
    int m = lb_clock(&lg, ms);
    char t[6] = "--:--";
    if (m >= 0) snprintf(t, sizeof t, "%02d:%02d", m / 60 % 24, m % 60);
    text(x, y, t);
}
static void stamp(int x, int64_t ms) { stamp_at(x, 90, ms); }

static void end_dot(int x, int filled, int told) {
    circle(x + 32, DOT_Y + 32, 64, filled && !told ? 0 : 7);
    if (filled && told) disc(x + 19, DOT_Y + 19, 26, TFT_WHITE);
}

static void wedge(int cx, int cy, plain_kind k, int u) {
    static const int W[4] = {1, 3, 5, 7}, H[4] = {1, 2, 2, 2};
    int y = cy - 7 * u / 2;
    for (int i = 0; i < 4; i++) {
        int r = k == K_LEARN ? 3 - i : i;
        fb.fillRect(cx - W[r] * u / 2, y, W[r] * u, H[r] * u, k == K_LEARN ? BLUE_ : PURPLE_);
        y += H[r] * u;
    }
}

static void draw_log() {
    plain &p = lg.p;
    if (p.held) return;
    int done = done_at != 0, open = p.state != ST_OUT, started = done || open;
    int64_t start_ms = p.start_ms, end_ms = p.end_ms;
    int start_told = p.start_told, end_told = p.end_told, ended = done;
    if (telling >= 0) {
        int64_t back = (int64_t)STEPS[step_at] * 60000;
        if (telling == END_END) { ended = 1; end_told = 1; end_ms = uptime_ms() - back; }
        else {
            start_ms = (open ? p.start_ms : (int64_t)uptime_ms()) - back;
            started = start_told = 1;
        }
    }
    end_dot(0, started, start_told);
    end_dot(64, ended, end_told);
    if (p.kind != K_WORK && !(started && start_told)) wedge(32, DOT_Y + 32, p.kind, 5);
    if (started) stamp(1, start_ms);
    if (ended) stamp(69, end_ms);
    if (failed_at) centred(4, "NOT SAVED");
    if (telling >= 0) {
        char t[10];
        snprintf(t, sizeof t, "-%d MIN", STEPS[step_at]);
        centred(4, t);
        tab("OK", 0); tab("MORE", 1);
    } else if (p.state == ST_PAUSED) {
        fb.fillRect(64 + 21, DOT_Y + 19, 7, 26, TFT_WHITE);
        fb.fillRect(64 + 36, DOT_Y + 19, 7, 26, TFT_WHITE);
        stamp(69, p.pause_ms);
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
    centred(3, GROUP[pg]);
    fb.drawFastHLine(0, 20, 128, TAB_);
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
        {8, 24, 63, 127, 63, 24, 8}};        /* back */
    static const char *const WORD[I_COUNT] = {"TODAY", "LIST", "LOG", "LOCK", "BACK"};
    for (int row = 0; row < 7; row++)
        for (int col = 0; col < 7; col++)
            if (ICON[mn.item][row] & (64 >> col)) fb.fillRect(22 + col * 12, 9 + row * 12, 12, 12, TFT_WHITE);
    tab(WORD[mn.item], 0); tab("NEXT", 1);
}

static void draw_today() {
    lb_totals t;
    char s[12] = "-:--";
    int known = lb_today(&lg, &t, uptime_ms());
    int64_t all = t.ms[K_WORK] + t.ms[K_TEACH] + t.ms[K_LEARN];
    centred(3, t.unplaced ? "AT LEAST" : "TODAY"); /* some time cannot be placed */
    if (known) duration(s, sizeof s, all);
    int w = (int)strlen(s) * 24 - 4, x = 64 - w / 2; /* twice the size */
    for (int i = 0; s[i]; i++)
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++) {
                const uint8_t *g = FONT[s[i] == ':' ? 36 : s[i] == '-' ? 37 : 26 + s[i] - '0'];
                if (g[row] & (16 >> col)) fb.fillRect(x + i * 24 + col * 4, 24 + row * 4, 4, 4, TFT_WHITE);
            }
    int y = 58;
    for (int k = K_TEACH; k <= K_LEARN; k++)
        if (t.ms[k]) {
            duration(s, sizeof s, t.ms[k]);
            wedge(20, y + 7, (plain_kind)k, 2);
            text(40, y, s);
            y += 16;
        }
    if (t.told_ms) {
        duration(s, sizeof s, t.told_ms);
        small_pair(8, 90, 12, 1, 1, 1, 1);
        text(40, 89, s);
    }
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
    if (r.kind != K_WORK && !r.start_told) wedge(32, DOT_Y + 32, (plain_kind)r.kind, 5);
    stamp(1, r.start_ms);
    if (!r.open) stamp(69, r.end_ms);
    tab("BACK", 0); tab("NEXT", 1);
}

static void draw_about() {
    if (mn.page == 0) {
        centred(3, "LOG OF");
        circle(64, 56, 60, 6);
        centred(49, lb_owner(&lg));
    } else if (mn.page == 1) {
        char s[12];
        centred(3, "ENTRIES");
        snprintf(s, sizeof s, "%d", (int)lg.core.n_marks);
        centred(28, s);
        centred(56, "ROOM");
        snprintf(s, sizeof s, "%d", (int)(BABB_MAX_MARKS - lg.core.n_marks));
        centred(80, s);
    } else draw_words(mn.page - 1, lb_owner(&lg));
    tab("BACK", 0); tab("NEXT", 1);
}

static void draw_menu() {
    if (mn.v == V_RING) draw_ring();
    else if (mn.v == V_TODAY) draw_today();
    else if (mn.v == V_LIST) draw_list();
    else if (mn.v == V_RECORD) draw_record();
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
    } else if (mn.v != V_HOME) draw_menu();
    else draw_log();
    show();
}

/* ---- writing ---- */

static void report(size_t from) {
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
    lb_anchor(&lg, (uint32_t)(tv.tv_sec / 60), tz, uptime_ms());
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
    if (failed) failed_at = millis() | 1;
    released();
    plain_buttons_init(&btn); /* a skipping press is not also a punch */
    last_input = millis();
    draw();
}

static int next_step(int end, int from) {
    for (int i = 0; i < NSTEPS; i++) {
        int at = (from + i) % NSTEPS;
        if (plain_can_tell(&lg.p, (plain_end)end, STEPS[at], uptime_ms())) return at;
    }
    return -1;
}

static void apply_log(plain_event ev) {
    size_t from = lg.core.n_marks;
    int wrote = 0;
    if (lb_stage_of(&lg) != LB_READY) { if (ev == EV_A) open_log(); return; }
    if (telling < 0 && !lg.p.held && (mn.v != V_HOME || ev == EV_BOTH)) {
        static int which[LB_MAX_RECORDS];
        if (menu_press(&mn, ev, filtered(which))) lg.p.held = 1;
        done_at = 0;
        return;
    }
    if (telling >= 0) {
        if (ev == EV_A) {
            wrote = lb_tell(&lg, (plain_end)telling, STEPS[step_at], uptime_ms());
            telling = -1;
        } else if (ev == EV_B) {
            step_at = next_step(telling, step_at + 1);
            if (step_at < 0) telling = -1;
        } else telling = -1; /* any hold cancels */
    } else if ((ev == EV_HOLD_A || ev == EV_HOLD_B) && !lg.p.held) {
        int end = ev == EV_HOLD_A ? END_START : END_END;
        step_at = next_step(end, 0);
        telling = step_at < 0 ? -1 : end;
        done_at = 0;
    } else wrote = lb_press(&lg, ev, uptime_ms());

    if (wrote < 0) failed_at = millis() | 1;
    if (lg.core.n_marks != from) {
        done_at = lg.p.state == ST_OUT ? millis() | 1 : 0;
        report(from);
    } else if (ev == EV_B || ev == EV_BOTH) done_at = 0;
    if (lg.p.state == ST_OUT && !done_at && !lg.p.chosen) lg.p.kind = K_WORK;
}

static void apply(plain_event ev) {
    if (ev == EV_NONE) return;
    last_input = millis();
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
        draw();
        mn = keep;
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
    Serial.begin(115200);
    Serial.setTxTimeoutMs(50);
    pinMode(0, INPUT_PULLUP);
    pinMode(47, INPUT_PULLUP);
    pinMode(TFT_BL, OUTPUT);
    backlight(0);
    tft.init();
    tft.setRotation(2);
    tft.fillScreen(TFT_BLACK);
    fb.createSprite(128, 128);
    plain_buttons_init(&btn);
    backlight(1);

    int ok = storage_flash_open(&journal) == 0;
    uint32_t boot = 0;
    if (ok) bjf_replay(&journal, max_boot, &boot);
    lb_init(&lg, boot + 1, bjf_storage(&journal));
    if (ok) {
        bjf_replay(&journal, replay, &lg);
        if (lg.core.next_seq <= journal.max_seq) lg.core.next_seq = journal.max_seq + 1;
    }
    lb_fold(&lg);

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
    uint32_t quiet = millis() - last_input;
    if (telling >= 0 && quiet > STEP_MS) { telling = -1; draw(); }
    /* a menu left alone goes home, so a press on a dark screen is never lost in it */
    if (mn.v != V_HOME && quiet > DARK_MS) { menu_home(&mn); draw(); }
    if (done_at && millis() - done_at > DONE_MS) { done_at = 0; lg.p.kind = K_WORK; draw(); }
    if (failed_at && millis() - failed_at > DONE_MS) { failed_at = 0; draw(); }
    /* only while out: punching out must stay a single press */
    if (mode == M_LOG && lg.p.state == ST_OUT && !lg.p.held && quiet > HOLD_MS) { lg.p.held = 1; draw(); backlight(0); }
    else if (lit && quiet > (mode == M_LOG ? DARK_MS : OPENING_DARK_MS)) backlight(0);
    delay(2);
}
