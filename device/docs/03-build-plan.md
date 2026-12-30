# Build plan — next iteration Babb PI for T-QT Pro

Direction: Morgen 2026-12-29 17:16 EST, push through and code ASAP.
Scope below is the smallest iteration honouring D-17..D-32 on device.

## Scope (in)
1. Coordinator: single-writer sequencer, occurrence latch, priority
   lanes, bounded queue, stub-first writes (D-32, spec doc 01).
2. Seams: portable C99 core (no Arduino/heap), journal behind storage
   interface, thin T-QT Pro port (buttons/display/flash/USB/monotonic).
   Characterization tests freeze preview behaviour before extraction (#2).
3. Six primaries, Mapping B eight gestures; lap = begin-while-running;
   REST selection offers regular REST or BREAK, span by grid (D-19/23/27).
4. Suspension pause: suspend/resume instance lives through; new instance
   begin while suspended; reflect dispositions (D-25/D-26).
5. Session/day: declared session, declared day boundary, date/time
   display, today framing visual confirmation (D-28 first step only).
6. Assembly + tray: projected assembly cited by punch; tray until next
   punch/screen sleep (D-24/D-29, doc 02).
7. Grid selection: customer numbers / job letters, small-identifier
   search on device.
8. Folds: totals by class, work-incl-related declared method (D-22),
   excess/unused shown (D-21), run/actor/wall/peak.
9. Single source of truth: totals always journal replay (#3);
   occurrence vs commit, monotonic 64-bit + boot identity (#6).

## Scope (out, explicitly)
Backdated/planning day selection UI (D-28 flag, later); model channel
(grant shape decided D-30, no model yet); sync/second Babb; networking;
character beyond existing home screen; designer tool (spec only, D-32).

## Record format — what it gates (Morgen deferred; recommendation only)
Recommendation stands: binary journal on device + JSONL export
(capacity, torn-write detection, versioning, integrity chain).
Coding proceeds without deciding: core writes through a storage
interface with two implementations — (a) in-memory/host file for tests,
(b) current NVS JSON for device continuity — and stub-first framing is
format-independent. The choice gates only: flash partition layout,
capacity numbers (#5), migration/recovery states (#4), export format.
None block core, coordinator, gestures, folds, or UI. Decision needed
before: first pocketable daily-use flash, or capacity measurement.

## Issue #1 pinning recommendation
Pin LilyGO T-QT upstream revision 230f0c0 (Setup211 in-tree, no vendor
delta — verified 2026-12-28) via fetch-with-hash script into a
gitignored vendor dir, hash recorded in repo; board JSON (4 KB) vendored
in-tree. Claim level: pinned inputs, not bit-identical (PlatformIO
embeds timestamps/paths). Genesis generator: retire from build path
(header committed); pin separately only if regeneration needed.
Rationale: submodule drags 33 MB TFT_eSPI into every clone; lib_deps
cannot pin a whole vendor tree; fetch-with-hash is explicit, auditable,
sets the pattern for future device ports. Owner choice still required.

## Order of work
1. Host core + tests (started, ~/workspace/babb-pi-next/core).
2. Characterization tests vs preview behaviour.
3. Port: buttons/gestures/latch, display today framing, NVS storage impl.
4. Flash, smoke, capture; OBS/REL rows; issue updates.
5. Crash-injection + flood probes (sequencer proof obligations).
