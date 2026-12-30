# Reliable experience — holistic plan (lab, 2026-12-29)

Standing: proposal/lab for owner review. Nothing adopted; no code changed.
Sheet: `babb-pi-splashsheet/lab-reliable-experience.html` (true-scale faces,
grammar diagram, layer diagram, failure faces, phase table).
Evidence: OBS-003 (grid confusing), OBS-004 (UI v5 crowded on device;
splashsheet composed above real resolution), v5 sheet (45 faces = depth),
true-scale sheet (128×128 budget), docs 01–08, D-16/D-18/D-23/D-24/D-29/
D-32/D-34–D-38.

## The law

One act makes one mark; the mark has a fixed meaning; marks accumulate in
order; confirmation is distinct from decoration; nothing is silently
erased; no state is silent. Rapid logging first — depth lives in layers
below the punch, never in front of it. Classical/enduring/galactic
reliability translated: same five marks, same gestures, same ledger line
on this device and the countless ones after; seams in the core, honesty
on the face, proof at every phase.

## Grammar (inspiration, lightly worn)

Sumerian tokens/bullae, cylinder seal, tally, Pacioli ledger, Bundy act,
NASA state discipline, Rams as editor. Discipline, not costume: no clay
texture, cuneiform decoration, telemetry cosplay, or surveillance framing
(the person makes and owns the record).

- Token shape = provenance only: filled punched, hollow reported (D-16),
  dashed planned. Activity = short code in fixed cell (letter entity,
  number work; names optional, codes-only higher opsec, D-36).
- Seal + punch number at commit: *this* entry sealed; then margin mark.
  Corrections are later entries referring back, never erasure (D-18).
- Ledger rules: hairline separates, double rule = total/day-close.
  Open punch visibly unmatched until closed.
- Tally grouped in fives for accumulation (laps/current hour), capped;
  numerals carry precision. Matching-halves = export chain verification.
- Bulla architecture: face = outside impression (present state, minimum
  to trust it); journal protected inside. Summary never pretends to be
  the whole record — unsynced/unanchored/incomplete wears its own mark.
- Colour redundant with shape/position, never sole carrier; one accent
  per face; inversion/red reserved for faults requiring action.

## Layers (depth preserved, punch never gated)

0 Glance (state/time/running-held/last sealed) → 1 Punch (six primaries,
lap, pause/resume, close; D-23) → 2 Tray (code/span/tag, D-29) →
3 Select/reflect (code list recent-first, dispositions, corrections) →
4 Totals (today first; wider windows labelled; wall-filtering owed) →
5 Host (anchor/export/archive via babb-sync; babb-app later, D-38).
Both-single leaves any layer; boundary punch never hostage (D-24);
occurrence latched at first stable edge.

## Face budget (true scale, non-negotiable)

128×128, 15.2064 mm. Header state ≤7 chars + bare time (WORK, not
COUNTING+time) / rule / one big number font 4 / ≤3 rows font 2 / rule /
one hint ≤20 chars font 1. Lists 4 items, filled cursor. SELECTED as CODE
row where relevant. Exact widths verified with `tft.textWidth()` on
device. Faces in lab sheet: home, counting, sealed-commit, held,
rest/break, reported, menu, pick-code, totals, sleep, locked, no-clock;
faults: NO LOG, LOG FULL/EXPORT, RECOVERED-gap, CAN'T RECORD, OVER,
WAITING ON YOU. Faults are faces, not serial output: what happened, what
is safe, one next act.

## Architecture: guarantees and limits

Guaranteed (host-proved): append-only binary journal stub-first + CRC
chain + recovery to last good prefix + typed gaps + atomic composite lap
(D-34/D-35); sequencer lanes boundary > disposition > anchor > facet >
model > sync, bounded loud refusal (D-32); monotonic durations, anchor
as journal mark, dead time never invented; tray facets write immediately
citing punch; NO JOURNAL refuses writes (never RAM-only); open instance
returns held after reboot; UI v5 view-model 45 faces + list grammar;
stack 16K + static structs after canary crash.

Limits, plainly: 512-mark core RAM table binds before journal capacity
(~14k pairs) — archive/truncate + carry-forward summary owed, warn well
before ceiling; power-cut proof on physical flash owed; wall estimate
same-boot minute-resolution, drift/sleep/battery unmeasured (screen
sleep ≠ proven low power); Bonjour view-only stub, radio undecided;
digit-wheel, wall-window totals, real `b` asset (visual-trials),
genesis/identity/model/sync absent — deliberately not faked. Profile-
first Babb code, not STREAM wire format/conformance (D-31).

## Phases

- P0 Freeze baseline: pin commit/binary/partition/vendor; suites green.
  Gate: reproducible build from clean clone.
- P1 True-scale drawing: re-cut firmware drawing to face budget; seal+seq
  at commit; token provenance; fault faces. Gate: owner reads at arm's
  length in sunlight; no face exceeds budget.
- P2 Bench ritual: anchor → punch day → tray/code → rest/break → close →
  export chain-verified. Gate: totals match the day.
- P3 Fault proof: power-cut before stub/after stub/mid-mark/sector-skip;
  absent/corrupt journal; 512 ceiling; queue flood. Gate: face states
  each outcome correctly.
- P4 Pocket week: real daily use, friction logged same-day. Gate: seven
  days, no silent state, no lost punch.
- P5 Power: measure currents, wake latch, brownout during NOR write,
  battery gauge. Gate: numbers, not adjectives.
- P6 Deepen: archive lifecycle, digit-wheel, wall totals, genesis/
  identity/Bonjour, rotating Babb locked screen. Gate: each addition
  preserves punch-first + visible failure.

## Open questions (owner)

Seal stamp animation vs static margin mark; WORK vs COUNTING wording;
rest elapsed-big vs LEFT-big; font 2 rows vs font 4 two-rows outdoors;
accent in sunlight vs colour-for-faults-only; tally ticks keep or drop;
tag countdown length; totals default view; reopen PIN timing.

## Rebuild landed in staging (2026-12-29)
True-scale drawing: header/rule/token/one big/<=3 rows/hint;
port/icons.h primary symbols + 32 icons extracted from lab bitmaps;
TODAY dense symbol rows; SET not SET FOR. Dense smooth font (VLW)
owed - bitmap font1 fallback in firmware, meaning unchanged.
Firmware compile on tpad owed.
