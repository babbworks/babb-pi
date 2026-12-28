#include <Arduino.h>
#include <TFT_eSPI.h>
#include <Preferences.h>
#include <driver/gpio.h>
#include "babb_bitmap.h"
#include "experimental_journal.h"

// Experimental reference-JSON journal; not a complete STREAM implementation.
constexpr int LEFT_PIN = 0;
constexpr int RIGHT_PIN = 47;
constexpr int BACKLIGHT_PIN = 10;
constexpr uint32_t DEBOUNCE_MS = 35;
constexpr uint32_t DOUBLE_MS = 350;
constexpr uint32_t HOLD_MS = 700;

TFT_eSPI display;
TFT_eSprite screen(&display);
enum class Page { Setup, Babb, Views, Clock };
enum class Kind { Work, Related, Break };
Page page = Page::Babb;
Kind kind = Kind::Work;
bool running = false;
uint64_t totals[3] = {0, 0, 0};
bool interrupted = false;
bool storageReady = false;
bool saveError = false;
uint32_t lastTick;
bool dirty = true;
Preferences preferences;
ExperimentalJournal journal;
bool journalAvailable = false;
bool journalError = false;
uint32_t createdAt = 0;
bool bonjourMode = false;
bool bothComboHandled = false;
float homeYaw = 0.0f;
float homeYawStart = 0.0f;
float homeYawTarget = 0.0f;
uint32_t homeMoveStarted = 0;
uint32_t homeMoveDuration = 0;
uint32_t nextHomeMove = 0;

struct SavedClock {
  uint32_t version;
  uint64_t totals[3];
  uint8_t kind;
  uint8_t wasRunning;
};

void saveClock() {
  if (!storageReady) { saveError = true; return; }
  SavedClock state{};
  state.version = 1;
  for (int i = 0; i < 3; ++i) state.totals[i] = totals[i];
  state.kind = static_cast<uint8_t>(kind);
  state.wasRunning = (running || interrupted) ? 1 : 0;
  saveError = preferences.putBytes("clock", &state, sizeof(state)) != sizeof(state);
}

void loadClock() {
  storageReady = preferences.begin("babb-preview", false);
  if (!storageReady) { saveError = true; return; }
  if (preferences.getBytesLength("clock") == 0) return;
  SavedClock state{};
  if (preferences.getBytesLength("clock") != sizeof(state) ||
      preferences.getBytes("clock", &state, sizeof(state)) != sizeof(state) ||
      state.version != 1 || state.kind > 2 || state.wasRunning > 1) {
    saveError = true;
    storageReady = false;
    return;
  }
  for (int i = 0; i < 3; ++i) totals[i] = state.totals[i];
  kind = static_cast<Kind>(state.kind);
  interrupted = state.wasRunning == 1;
  // A running interval since the last saved transition is unknowable.
  running = false;
}

struct Button {
  explicit Button(int buttonPin) : pin(buttonPin) {}
  int pin;
  bool raw = false, stable = false, held = false, pending = false;
  uint32_t changed = 0, pressed = 0, released = 0;
};
Button left{LEFT_PIN}, right{RIGHT_PIN};

const char *kindName() {
  switch (kind) {
    case Kind::Work: return "WORK";
    case Kind::Related: return "RELATED";
    case Kind::Break: return "BREAK";
  }
  return "";
}

const char *kindCode() {
  switch (kind) {
    case Kind::Work: return "work";
    case Kind::Related: return "related";
    case Kind::Break: return "break";
  }
  return "work";
}

void createJournal() {
  if (!journalAvailable || !storageReady) { journalError = true; return; }
  if (preferences.getBytesLength("clock") == sizeof(SavedClock) &&
      !preferences.isKey("prestream")) {
    SavedClock prior{};
    if (preferences.getBytes("clock", &prior, sizeof(prior)) != sizeof(prior) ||
        preferences.putBytes("prestream", &prior, sizeof(prior)) != sizeof(prior)) {
      journalError = true;
      return;
    }
  }
  if (!journal.create()) { journalError = true; return; }
  for (int i = 0; i < 3; ++i) totals[i] = 0;
  kind = Kind::Work;
  running = false;
  interrupted = false;
  saveClock();
  createdAt = millis();
  page = Page::Babb;
}

void switchKind(Kind next) {
  const bool wasRunning = running;
  if (wasRunning && !journal.stop()) {
    journalError = true;
    interrupted = true;
    running = false;
  } else {
    kind = next;
    if (wasRunning && !journal.start(kindCode())) {
      journalError = true;
      running = false;
    }
  }
  saveClock();
}

void face() {
  screen.drawBitmap(38, 8, babbBitmap, 52, 62, TFT_WHITE);
}

void animatedFace() {
  const float radians = homeYaw * 0.0174532925f;
  const float horizontalScale = cosf(radians);
  const float perspective = sinf(radians) * 0.10f;
  constexpr int sourceStride = 7;
  constexpr int centerX = 26;
  constexpr int centerY = 31;
  for (int y = 0; y < 62; ++y) {
    for (int x = 0; x < 52; ++x) {
      const uint8_t bits = pgm_read_byte(&babbBitmap[y * sourceStride + x / 8]);
      if ((bits & (0x80 >> (x & 7))) == 0) continue;
      const float dx = x - centerX;
      const float dy = y - centerY;
      // A yaw turn foreshortens Babb's width and adds a slight perspective lean.
      const int px = 64 + static_cast<int>(dx * horizontalScale + dy * perspective + 0.5f);
      const int py = 32 + y - centerY;
      if (px >= 0 && px < 128 && py >= 0 && py < 128)
        screen.drawPixel(px, py, TFT_WHITE);
    }
  }
}

void bundyIcon() {
  // Small monochrome Bundy time recorder: clock face above a timecard slot.
  screen.drawRoundRect(43, 36, 42, 49, 5, TFT_WHITE);
  screen.drawRoundRect(47, 40, 34, 25, 4, TFT_WHITE);
  screen.drawCircle(64, 52, 9, TFT_WHITE);
  for (int tick = 0; tick < 12; ++tick) {
    const float angle = tick * 0.523599f - 1.570796f;
    const int x1 = 64 + static_cast<int>(7.0f * cosf(angle));
    const int y1 = 52 + static_cast<int>(7.0f * sinf(angle));
    const int x2 = 64 + static_cast<int>(8.0f * cosf(angle));
    const int y2 = 52 + static_cast<int>(8.0f * sinf(angle));
    screen.drawLine(x1, y1, x2, y2, TFT_WHITE);
  }
  screen.drawLine(64, 52, 64, 46, TFT_WHITE);
  screen.drawLine(64, 52, 69, 54, TFT_WHITE);
  screen.fillCircle(64, 52, 1, TFT_WHITE);
  screen.drawLine(47, 68, 81, 68, TFT_WHITE);
  screen.drawRoundRect(50, 71, 28, 8, 1, TFT_WHITE);
  screen.drawLine(54, 74, 73, 74, TFT_WHITE);
  screen.drawPixel(55, 76, TFT_WHITE);
  screen.drawPixel(60, 76, TFT_WHITE);
  screen.drawPixel(65, 76, TFT_WHITE);
  screen.drawPixel(70, 76, TFT_WHITE);
  screen.drawLine(43, 82, 85, 82, TFT_WHITE);
  screen.drawLine(39, 50, 43, 50, TFT_WHITE);
  screen.drawLine(85, 50, 89, 50, TFT_WHITE);
  screen.drawPixel(40, 53, TFT_WHITE);
  screen.drawPixel(88, 53, TFT_WHITE);
}

void render() {
  screen.fillScreen(TFT_BLACK);
  screen.setTextColor(TFT_WHITE, TFT_BLACK);
  screen.setTextDatum(MC_DATUM);
  if (page == Page::Setup) {
    face();
    screen.drawString("Human?", 64, 80, 2);
    screen.drawString(journalError ? "LOG ERROR" : "left: create", 64, 101, 1);
    screen.drawString("EXPERIMENTAL", 64, 116, 1);
  } else if (page == Page::Babb) {
    if (bonjourMode) {
      face();
      screen.drawString("Bonjour!", 64, 101, 2);
    } else {
      const bool recent = createdAt && millis() - createdAt < 2200;
      if (recent) face();
      else animatedFace();
      screen.drawString(recent ? "Genesis!" : "Babb", 64, 77, 2);
      screen.drawString(recent ? "" : "Time to act! >", 64, 96, 1);
      screen.drawString(journalError ? "LOG ERROR" : "A  EXP LOG", 64, 116, 1);
    }
  } else if (page == Page::Views) {
    bundyIcon();
    screen.drawString("Bundy Clock", 64, 95, 2);
    screen.drawString("left: select", 64, 117, 1);
  } else {
    const uint64_t displayed = kind == Kind::Work
        ? totals[static_cast<int>(Kind::Work)] + totals[static_cast<int>(Kind::Related)]
        : totals[static_cast<int>(kind)];
    const uint64_t seconds = displayed / 1000;
    char timeText[20];
    snprintf(timeText, sizeof(timeText), "%02llu:%02llu:%02llu",
             static_cast<unsigned long long>(seconds / 3600),
             static_cast<unsigned long long>((seconds / 60) % 60),
             static_cast<unsigned long long>(seconds % 60));
    screen.drawString(kindName(), 64, 20, 2);
    screen.drawString(timeText, 64, 51, 2);
    screen.drawString(interrupted ? "INTERRUPTED" : (running ? "RUNNING" : "PAUSED"), 64, 76, 1);
    screen.drawString(journalError || saveError ? "LOG ERROR" : "A  EXP LOG", 64, 113, 1);
  }
  screen.pushSprite(0, 0);
  dirty = false;
}

// A frame is a header followed by exactly 128*128 RGB565 big-endian bytes.
void captureFrame() {
  Serial.println("BABB_FRAME 128 128 RGB565");
  uint8_t row[256];
  for (int y = 0; y < 128; ++y) {
    for (int x = 0; x < 128; ++x) {
      uint16_t pixel = screen.readPixel(x, y);
      row[2 * x] = pixel >> 8;
      row[2 * x + 1] = pixel & 0xff;
    }
    Serial.write(row, sizeof(row));
  }
}

void single(bool isLeft) {
  if (page == Page::Setup) {
    if (isLeft) createJournal();
  } else if (page == Page::Babb) {
    if (!isLeft) page = Page::Views;
  } else if (page == Page::Views) {
    if (isLeft) page = Page::Clock;
    else page = Page::Babb;
  } else if (isLeft) {
    if (journalError) return;
    if (running) {
      if (!journal.stop()) { journalError = true; interrupted = true; }
      running = false;
    } else {
      if (journal.start(kindCode())) { running = true; interrupted = false; }
      else journalError = true;
    }
    saveClock();
  } else {
    if (!journalError) switchKind(kind == Kind::Break ? Kind::Work : Kind::Break);
  }
  dirty = true;
}

void heldRight() {
  if (page == Page::Clock) {
    if (!journalError) switchKind(kind == Kind::Related ? Kind::Work : Kind::Related);
    dirty = true;
  }
}

void updateButton(Button &button, bool isLeft, uint32_t now) {
  bool reading = digitalRead(button.pin) == LOW;
  if (reading != button.raw) { button.raw = reading; button.changed = now; }
  if (reading != button.stable && now - button.changed >= DEBOUNCE_MS) {
    button.stable = reading;
    if (reading) {
      button.pressed = now;
      button.held = false;
    } else if (!button.held) {
      if (button.pending && now - button.released <= DOUBLE_MS) {
        button.pending = false;
        if (page != Page::Setup) page = isLeft ? Page::Babb : Page::Views;
        dirty = true;
      } else {
        button.pending = true;
        button.released = now;
      }
    }
  }
  if (button.stable && !button.held && now - button.pressed >= HOLD_MS) {
    button.held = true;
    button.pending = false;
    if (!isLeft) heldRight();
  }
  if (button.pending && !button.stable && now - button.released > DOUBLE_MS) {
    button.pending = false;
    single(isLeft);
  }
}

void setup() {
  Serial.begin(115200);
  loadClock();
  journalAvailable = journal.open();
  if (!journalAvailable) journalError = true;
  if (journalAvailable && journal.exists()) {
    if (!journal.replay(totals, interrupted)) journalError = true;
    running = false;
  } else {
    page = Page::Setup;
  }
  pinMode(LEFT_PIN, INPUT_PULLUP);
  pinMode(RIGHT_PIN, INPUT_PULLUP);
  gpio_hold_dis(static_cast<gpio_num_t>(BACKLIGHT_PIN));
  pinMode(BACKLIGHT_PIN, OUTPUT);
  digitalWrite(BACKLIGHT_PIN, LOW);
  display.init();
  display.setRotation(2);
  screen.setColorDepth(16);
  if (!screen.createSprite(128, 128)) {
    Serial.println("Babb preview: screen buffer allocation failed");
    while (true) delay(1000);
  }
  digitalWrite(BACKLIGHT_PIN, LOW);
  lastTick = millis();
  Serial.println("Babb experimental GEN2 reference-JSON journal; not STREAM wire");
}

void loop() {
  const uint32_t now = millis();
  const uint32_t delta = now - lastTick;
  lastTick = now;
  static uint32_t lastPaint = 0;
  static uint32_t lastHeartbeat = 0;
  if (page == Page::Babb && !bonjourMode && !(createdAt && now - createdAt < 2200) && now >= nextHomeMove) {
    if (homeMoveDuration == 0) {
      homeYawStart = homeYaw;
      homeYawTarget = random(0, 4) == 0 ? 0.0f : static_cast<float>(random(-58, 59));
      homeMoveStarted = now;
      homeMoveDuration = random(140, 281);
      nextHomeMove = now + homeMoveDuration;
    }
  }
  if (page == Page::Babb && !bonjourMode && homeMoveDuration != 0 &&
      !(createdAt && now - createdAt < 2200)) {
    const float progress = min(1.0f, static_cast<float>(now - homeMoveStarted) / homeMoveDuration);
    const float eased = progress * progress * (3.0f - 2.0f * progress);
    homeYaw = homeYawStart + (homeYawTarget - homeYawStart) * eased;
    dirty = true;
    if (progress >= 1.0f) {
      homeYaw = homeYawTarget;
      homeMoveDuration = 0;
      nextHomeMove = now + random(80, 181);
    }
  }
  if (now - lastHeartbeat >= 5000) {
    Serial.println("Babb experimental journal running");
    lastHeartbeat = now;
  }
  if (running) totals[static_cast<int>(kind)] += delta;
  updateButton(left, true, now);
  updateButton(right, false, now);
  if (page == Page::Babb && left.stable && right.stable && !bothComboHandled) {
    bothComboHandled = true;
    bonjourMode = !bonjourMode;
    left.pending = false;
    right.pending = false;
    left.held = true;
    right.held = true;
    if (bonjourMode) {
      homeYaw = 0.0f;
      homeMoveDuration = 0;
    }
    dirty = true;
  }
  if (!left.stable || !right.stable) bothComboHandled = false;
  if (running && now - lastPaint >= 250) dirty = true;
  if (createdAt && now - createdAt >= 2200) { createdAt = 0; dirty = true; }
  if (dirty) { render(); lastPaint = now; }
  if (Serial.available()) {
    const int command = Serial.read();
    if (command == 's') captureFrame();
    else if (command == 'j') journal.exportTo(Serial);
  }
  delay(5);
}
