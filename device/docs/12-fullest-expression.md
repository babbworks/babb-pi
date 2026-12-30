# Fullest current expression — 2026-12-29

Owner direction: build everything missing. What landed, and
what remains honestly partial. No pushes in this pass.

## Landed (host-proved, `make test-all` green)

- **RUNRUN fix**: token label yields when status/breadcrumb
  would meet it on the token row (geometry asserted all faces).
- **Reported/planned entry**: menu ADD REPORTED (hollow,
  counts, D-16) / ADD PLANNED (dashed, future, never counts);
  kind→code→day→hour→minute→length→save wheels; one atomic
  entry-span mark (claimed wall + duration + code); future
  reported / past planned / no-clock saves refuse loudly.
  History shows hollow/dashed token icons.
- **Digit wheel**: `new...` in code/correct/add contexts;
  R1/L1 spin A–Z 0–9 -, R-hold add, L-hold delete,
  both-single done; new code joins the code list.
- **Genesis ceremony**: empty log → GENESIS face, both-hold
  human confirmation writes the birth session mark once;
  LOG_MADE face follows. Grants nothing by itself.
- **Launch/boot faces wired**: app_boot selects GENESIS /
  POWER_BACK (interrupted held) / ARCHIVED / UPDATED / LEGEND;
  WAKE transient on sleep wake, press consumed.
- **Clock-set action**: DAY>CLOCK SET request face; USB anchor
  arrival satisfies it and shows CLOCK SET with the time.
- **Close/reopen marks**: day close writes enacted session
  mark; reopen from locked writes reported session mark,
  never a deletion; restore derives day_closed from marks.
- **Export/archive lifecycle**: DAY>EXPORT face, serial EXPORT
  completion unlocks ARCHIVE; archive writes checkpoint mark.
  Archive before export refuses.
- **Wall-window totals**: TODAY/WEEK(Mon)/MONTH filter spans by
  placed wall start (claimed entry wall or anchor-placed
  punch); unplaced spans excluded from windows, counted in
  ALL TIME, labelled on the face. Dense TODAY filtered too.
- **Smooth font**: DejaVu Sans 11px rendered to 4-bit alpha
  glyphs (`port/font_smooth.h`, 2.4 KB, regenerable via
  `tools/gen_smooth_font.py`); firmware blends dense rows.
- **Bonjour mechanism**: `port/bonjour` — BLE advertisement
  payload (code+place+offers only, never name/identity/log),
  peer table with stale fade, ask/waiting/granted/denied,
  scoped expiring grants, silence never yes. App NEARBY flow
  wired to it.

## Honest partials

- **BLE radio driver not built**: firmware stub behind
  `BABB_BLE` (default off). Until it lands NEARBY hears no
  peers and says so. Payload/state machine are host-proved;
  on-air behaviour, power cost, and GATT ask transport are not.
- **Archive truncate not automated**: checkpoint mark +
  lifecycle faces exist; erasing the journal partition remains
  the explicit serial `FORMAT-JOURNAL CONFIRM` after a
  verified export. Carry-forward summary totals not yet folded.
- **Genesis grants nothing**: identity/operator/Bonjour trust
  root still absent by design, not faked.
- **Firmware not compiled here**: PlatformIO compile/flash on
  tpad owed (smooth-font blending + new modes on device).
- Real Babb `b` mark still placeholder (visual-trials access).
- Week/month windows place spans by start wall; a span
  crossing a boundary counts wholly in its start window
  (declared method, revisit if it bites).
