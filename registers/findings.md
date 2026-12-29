# Findings (FND)

Audit and review findings in fix order, append-only history: rows are struck with date and reason when retired, never deleted.

| ID | Finding | Status |
| --- | --- | --- |
| FND-001 | Fresh clone cannot rebuild firmware: `platformio.ini` points at `/tmp` vendor paths; genesis generator imports STREAM reference kernel from outside repo, unpinned in firmware tree. | open, cheapest first |
| FND-002 | No core/journal/device-port seam: `main.cpp` mixes pins, gestures, pages, clock, persistence, rendering, animation; journal coupled directly to NVS. | open |
| FND-003 | Two sources of clock truth (journal replay vs saved-state blob), no stated disagreement rule. | open |
| FND-004 | Failure paths can strand device in LOG ERROR; genesis-template change can brick existing journals (byte-for-byte replay compare, no version/migration). | open |
| FND-005 | NVS capacity unmeasured; two records per start/stop. | open |
| FND-006 | Gesture-classifier latency is inside recorded boundaries unless occurrence time is captured at the edge. | open |
| FND-007 | Session per-boot, totals forever: "how much today?" not answerable. | open |
| FND-008 | Identity/authority placeholders (incl. `$open`-style grants) must not harden. | open |
| FND-009 | Archive docs lag branch: MAP old name/"nothing built", D-13 build-nothing, read order omits first-device proposal. | open |
| FND-010 | Tests exist as probes, not a suite; no conformance run. | open |
