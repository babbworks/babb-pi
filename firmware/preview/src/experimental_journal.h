#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>
#include "genesis_record.h"

// Device-specific experimental reference-JSON journal. It is not the
// standardized STREAM wire format and does not implement the full kernel.
class ExperimentalJournal {
 public:
  bool open() {
    if (!store.begin("babb-gen2", false)) return false;
    available = true;
    created = store.isKey("genesis");
    while (store.isKey(keyFor(count).c_str())) ++count;
    boot = String("boot-") + String(esp_random(), HEX);
    session = String("session-") + String(esp_random(), HEX);
    lastAnchor = millis();
    return true;
  }

  bool exists() const { return created; }

  bool replay(uint64_t totals[3], bool &gap) {
    if (!created || store.getString("genesis") != GENESIS_RECORD) return false;
    for (int i = 0; i < 3; ++i) totals[i] = 0;
    gap = false;
    String clockBoot, openKey, openBoot, openKind;
    uint64_t clock = 0, begin = 0;
    for (uint32_t i = 0; i < count; ++i) {
      const String row = store.getString(keyFor(i).c_str());
      const String rowBoot = field(row, "boot");
      if (!rowBoot.length()) return false;
      if (row.indexOf("\"kind\":\"anchor\"") >= 0) {
        if (clockBoot != rowBoot) {
          if (openKey.length()) { gap = true; openKey = ""; }
          clockBoot = rowBoot;
          clock = 0;
        }
        const int index = row.indexOf("\"jump\":");
        if (index < 0) return false;
        clock += strtoul(row.c_str() + index + 7, nullptr, 10);
      } else if (row.indexOf("\"kind\":\"act\"") >= 0) {
        const String rowKey = field(row, "key");
        const String rowKind = field(row, "k");
        if (!rowKey.length() || !rowKind.length() || clockBoot != rowBoot) return false;
        if (row.indexOf("\"phase\":2") >= 0) {
          if (openKey.length()) return false;
          openKey = rowKey;
          openKind = rowKind;
          openBoot = rowBoot;
          begin = clock;
        } else if (row.indexOf("\"phase\":1") >= 0) {
          if (openKey != rowKey || openKind != rowKind || openBoot != rowBoot || clock < begin)
            return false;
          int slot = rowKind == "work" ? 0 : rowKind == "related" ? 1 : rowKind == "break" ? 2 : -1;
          if (slot < 0) return false;
          totals[slot] += clock - begin;
          openKey = "";
        } else return false;
      } else return false;
    }
    if (openKey.length()) gap = true;
    return true;
  }

  bool create() {
    if (!available || created) return false;
    const size_t length = strlen(GENESIS_RECORD);
    if (store.putString("genesis", GENESIS_RECORD) != length) return false;
    created = true;
    return true;
  }

  bool start(const char *kind) {
    if (!created || active.length() != 0) return false;
    active = String("interval-") + String(count + 1);
    activeKind = kind;
    if (!anchor() || !append(boundary(BEGIN_RECORD))) {
      active = "";
      return false;
    }
    return true;
  }

  bool stop() {
    if (!created || active.length() == 0) return false;
    if (!anchor() || !append(boundary(END_RECORD))) return false;
    active = "";
    return true;
  }

  void exportTo(Stream &output) {
    output.println("BABB_EXPERIMENTAL_GEN2_JSONL_BEGIN");
    if (created) output.println(store.getString("genesis"));
    for (uint32_t i = 0; i < count; ++i) output.println(store.getString(keyFor(i).c_str()));
    output.println("BABB_EXPERIMENTAL_GEN2_JSONL_END");
  }

 private:
  Preferences store;
  bool available = false;
  bool created = false;
  uint32_t count = 0;
  uint32_t lastAnchor = 0;
  String boot, session, active, activeKind;

  String field(const String &row, const char *name) const {
    const String marker = String("\"") + name + "\":\"";
    const int start = row.indexOf(marker);
    if (start < 0) return "";
    const int from = start + marker.length();
    const int end = row.indexOf('"', from);
    return end < 0 ? "" : row.substring(from, end);
  }

  String keyFor(uint32_t index) const {
    char key[12];
    snprintf(key, sizeof(key), "e%08lu", static_cast<unsigned long>(index));
    return String(key);
  }

  bool append(const String &record) {
    if (!created || count >= 99999999) return false;
    const String key = keyFor(count);
    if (store.isKey(key.c_str())) return false;
    if (store.putString(key.c_str(), record) != record.length()) return false;
    ++count;
    return true;
  }

  bool anchor() {
    const uint32_t now = millis();
    const uint32_t delta = now - lastAnchor;
    String record(ANCHOR_RECORD);
    record.replace("boot-placeholder", boot);
    record.replace("123456789", String(delta));
    if (!append(record)) return false;
    lastAnchor = now;
    return true;
  }

  String boundary(const char *format) const {
    String record(format);
    record.replace("boot-placeholder", boot);
    record.replace("key-placeholder", active);
    record.replace("session-placeholder", session);
    record.replace("kind-placeholder", activeKind);
    return record;
  }
};
