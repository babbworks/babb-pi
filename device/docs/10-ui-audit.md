# UI audit — on-device findings, 2026-12-29 21:07 EST

Owner observations (rebuild `24c8d6b` loaded): bottom rule crowded
by 3–4 text lines; `running x5 held x4` crowding counting numbers;
inconsistent grey/white; hint "hold" truncated to "ho". All four
confirmed in code, plus three more found by audit. No pushes in
this pass; firmware compile/flash on tpad still owed.

## Root causes and fixes

1. **Bottom rule crowding.** Rows started y72 (big faces) pitch 16,
   font2 ~16px: third row spanned 104–120, crossing rule at 112.
   Dense rows ran 42+7×11=119 into rule/hint. Fix: geometry budget
   in `ui.h` — big faces ≤2 rows (y72, ends 104), plain ≤3 rows
   (y48, ends 96), list 4×16 from y42 (ends 106), dense 6×10 from
   y36 + summary y100 (ends 108), rule 112, hint 119–127. Rest
   face now SET + LEFT-or-OVER (was SET/LEFT/OVER three rows).
2. **Running/held crowding.** `RUNNING x5 HELD x4` was split at the
   last space into label `RUNNING x5 HELD` + value `x4`, drawn
   label-left/value-right in font2 — guaranteed collision. Fix:
   new `status` field, font1 right-aligned on the token row:
   `RUN x5 HELD x4`. Counting rows are now CODE and PUNCH only.
3. **Hint truncation.** Default hint `R next  L back  R-hold pick`
   (27 chars) was hard-cut at 20 → `…R-ho`. Fix: every hint is a
   complete phrase ≤20 chars (`R/L move Rh pick`, `L lap R pause`,
   `Rh close Lh leave`…); over-length falls back whole, never
   mid-word. Test asserts ≤20 on all 45 faces.
4. **Grey/white inconsistency.** Labels/hint/token-label were
   `TFT_DARKGREY`, values white, dense rows all white, list white,
   header mixed. Fix: colour roles in `ui.h` — PRIMARY (data,
   state time, big, list item, dense code+value), MUTED (row
   labels, hint, token label, status, summary label), RULE
   (hairlines), accent `color565` only for state word, token,
   header icon, list cursor. One role, one colour, every face.
5. **Header icon never drawn.** `m.icon` existed; `draw()` ignored
   it, and the 32-icon set was unused except dense symbols. Fix:
   `UI_ICON_BITMAPS` table, family icon drawn header-left on every
   face, menu/master/nearby list items carry icon prefixes
   (`ui_list.icons[]`).
6. **Crash found:** SLEEP_RUNNING used a two-`%s` format with one
   argument (segfault on host probe). Fixed.
7. **Header time carried seconds** (`19:08:44` → truncated
   `19:08:4`). Header/NOW/big now slice `HH:MM`.
8. **Silent truncation:** row labels >15 chars were cut mid-word
   (`can't record ye`), totals-by-code showed ≤3 of up to 7 rows,
   master week/month/all showed only 2 of 6 classes. Fix: lines
   shortened to fit (label ≤10, value ≤9, asserted all faces);
   code/tag/combo totals and master faces are dense 6-row faces.

## Coverage: where screens enter

Reachable in app flow today (26): START_HOLD (boot, both-hold
past), LAUNCH_NO_LOG / NO_LOG / LOG_FULL (journal state),
HOME_TODAY / HOME_NO_CLOCK (idle, anchored or not), COUNTING,
HELD, REST_OR_BREAK → REST / BREAK / BREAK_OVER, MENU (both-1),
PICK_CODE (menu or tray-open both-1), MASTER_PICK (menu TOTALS),
TOTALS_TODAY / MASTER_WEEK / MASTER_MONTH / MASTER_ALL (wired
this pass via APP_FACE; was dead-end), CODES_READ (menu, wired
this pass; was dead), NEARBY_LIST → NEARBY_ONE (wired this pass),
CLOSE_DAY (both-hold or menu), DAY_CLOSED (locked),
SLEEP_IDLE / SLEEP_RUNNING (60s idle).

Built-only, not reachable (19): START_AUTO (variant unchosen),
MAKE_LOG, LOG_MADE, POWER_BACK, WAKE, ARCHIVED, UPDATED (launch
boot-flow selection unwired), LAP (lap punch shows COUNTING; no
transient face), TAG_WAITING (tray countdown unwired),
TOTALS_CODE / TOTALS_TAG / TOTALS_COMBO (no menu path yet),
NEARBY_LOOKING / ASK / WAITING / ASKED / GRANTED (no radio;
view-only stubs, labelled), REOPEN_DAY (locked both-hold reopens
directly), CLOCK_SET (anchor over USB redraws home; no transient).

## Coverage: icons

Drawn now: header family icon every face (seal, log-no, log-ok,
power, home, sleep, archive, update, menu, lap, waiting, over,
code, tag, totals, nearby, day-close, lock, anchor, log-full);
primary symbols in dense TODAY/totals rows; list prefixes
(totals/code/nearby/day-close). Reserved, bitmaps ready, not yet
drawn: back, next, pick, new, profile, check, reported, planned
(provenance tokens are shapes, not icons), clock, export,
battery (GPIO4 unmeasured), warning, export/archive rows on a
future host face. Whole set 32×9 bytes + 6 symbols.

## Verification

Host `make test-all` green: core 20, port 28, characterization 6,
journal-grid 46, crash-flood 1,576/14,067 0 findings, flash 34,
ui 972 checks (budget asserted across all 45 faces), tools pass.
Not verified: PlatformIO compile, on-device appearance, font2
proportional widths at label 10 + value 9 (arithmetic budget,
needs owner eye), smooth-font dense rows (bitmap font1 fallback).

## Fuller system pass — 2026-12-29 21:16 EST

Punch depth: lap transient face (`APP_LAP`, 1.5 s, then tag wait;
any gesture falls through, punch never gated); tag waiting wired
(`APP_TAG_WAIT`, 30 s tray countdown via `app_tick`, both-single
opens code pick after punch, expiry closes tray per D-29); held
disposition offers (both-single while held: RESUME / END HELD
reported disposition / KEEP HELD / MENU, none forced, D-26);
rest span selection (OPEN/10/15/20/30/45/60, BREAK defaults 30,
occurrence latched at R-hold edge, D-27).

Review depth: menu TODAY opens history list (recent-first
instances, segment durations, held never accrues); picking a row
corrects its code through the code list as a reported facet
citing the punch seq (`babb_correct_assoc`, D-18) — supersedes,
never edits, latest facet wins even on closed spans. Totals menu
paths BY CODE / BY TAG / COMBO wired; by-tag counts facet assoc
only (NO TAG shown), by-code/combo use facet-resolved assoc.

Coverage: **31 of 45 faces reachable** (was 26; +LAP,
+TAG_WAITING, +TOTALS_CODE, +TOTALS_TAG, +TOTALS_COMBO).
Built-only (14): START_AUTO, MAKE_LOG, LOG_MADE, POWER_BACK,
WAKE, ARCHIVED, UPDATED (launch boot-flow), NEARBY_LOOKING /
ASK / WAITING / ASKED / GRANTED (no radio, view-only stubs),
REOPEN_DAY, CLOCK_SET.

Verification: ui 1016 checks, port 30; full suite below.
Owed: PlatformIO compile/flash, owner eye on tag countdown and
history row abbreviations (4-char class), digit-wheel new code.
