# Navigation — menu/back grammar, 2026-12-29

Owner finding: additions visible on device, navigation confusing.
Root cause: both-single meant four different things (menu, code
list, held offers, leave-to-home), leaving a list always jumped
home instead of back one layer, and no face showed where you were
or how to get back. This pass makes one law and teaches it in
every hint.

## The law

- **Both-single opens MENU from the punch layer** (home, counting,
  lap, tag wait, held) **and steps BACK one layer everywhere
  else.** L-hold is also back in lists and faces.
- **List grammar everywhere:** R1 next, L1 prev, R-hold pick,
  both-single / L-hold back. Punch gestures (L2, R2) are inert in
  lists — no accidental marks while navigating.
- **Punch layer only punches:** L1 WORK/lap, L2 LEARN, L-hold
  TEACH, R1 pause/resume, R2 RELATED, R-hold REST select,
  both-hold close day. To punch from a menu: both-single back to
  home first. Lap/tag faces never gate a punch.
- **Picking an action completes to home** (code picked, correction
  written, held resumed/ended, rest started). Picking a layer
  goes deeper; back returns with the cursor where you left it.
- **Visible back path:** breadcrumb top-right on the token row
  (`HOME>MENU`, `MENU>TOTALS`, `TOTALS>VIEW`, `TODAY>FIX`…);
  punch faces show `RUN xN HELD xN` there instead. Every hint
  names the back gesture (`Rh pick both back`, `both menu CODE`).

## Menu layers

`TODAY / TOTALS / CODE / ADD REPORTED / ADD PLANNED / NEARBY /
DAY / HELP`, in that order.

- TODAY — history list; pick a row to correct its code
  (superseding facet, D-18); back to menu.
- TOTALS — TODAY / BY CODE / BY TAG / COMBO / THIS WEEK /
  THIS MONTH / ALL TIME; pick shows the face; back to the
  totals list, then menu, then home.
- CODE — recent-first code list, `-- none --` first, `new...`
  last opening the digit/letter wheel (R1/L1 spin, R-hold add,
  L-hold delete, both-single done).
- ADD REPORTED — hollow-token entry making up a missed punch
  (D-16): kind → code → day → hour → minute → length → save.
  Counts in totals, labelled reported, never runs. Future
  starts refuse; no clock refuses (nothing invented).
- ADD PLANNED — dashed-token future entry, same wheels.
  Never counts, never runs; past starts refuse.
  While the tray is open after a punch, both-single opens the
  menu with the cursor already on CODE, so tagging stays
  both-single → R-hold → pick.
- NEARBY — Bonjour presence state machine (port/bonjour):
  listening shares nothing, pick peer → ask → waiting →
  granted/denied, grants scoped and expiring. BLE radio driver
  not in this build (BABB_BLE stub); no peer is invented, so
  the list honestly reads `none heard` until the driver lands.
- DAY — CLOSE DAY (session mark), REOPEN DAY (reported mark
  from locked, never deletion), CLOCK SET (request face; USB
  anchor arrival satisfies it), EXPORT (USB lifecycle face;
  serial export unlocks ARCHIVE), ARCHIVE (checkpoint mark
  after verified export; partition truncate stays explicit
  serial act).
- HELP — LEGEND (six kind symbols + token), GESTURES, CODES
  READ. The legend is also the **first-use face**: start screen
  both-hold lands on it once per boot, both-single back home.
- A held instance adds a contextual **HELD** item on top of the
  menu: RESUME / END HELD / KEEP HELD / MENU, none forced (D-26).

## Gesture table, every mode

`—` = inert by design. Back = both-single or L-hold.

| Mode | L1 | L2 | L-hold | R1 | R2 | R-hold | both-1 | both-hold |
|---|---|---|---|---|---|---|---|---|
| START | — | — | — | — | — | — | — | legend |
| LEGEND (first use) | — | — | back | — | — | — | back home | — |
| SLEEP | wake* | wake* | wake* | wake* | wake* | wake* | wake* | wake* |
| NORMAL (home/counting/held/rest) | WORK/lap | LEARN | TEACH | pause/resume | RELATED | REST select | MENU | close day |
| LAP (1.5 s) | punch† | punch† | punch† | pause† | punch† | REST† | MENU (CODE preset) | close day† |
| TAG_WAIT (30 s) | punch† | punch† | punch† | pause† | punch† | REST† | MENU (CODE preset) | close day† |
| MENU | prev | — | back home | next | — | pick layer | back home | — |
| TODAY history | prev | — | back menu | next | — | correct row | back menu | — |
| TOTALS list | prev | — | back menu | next | — | show face | back menu | — |
| CODE list | prev | — | back menu | next | — | pick → home | back menu | — |
| CORRECT list | prev | — | back TODAY | next | — | fix → home | back TODAY | — |
| NEARBY list | prev | — | back menu | next | — | show one | back menu | — |
| DAY list | prev | — | back menu | next | — | pick | back menu | — |
| HELP list | prev | — | back menu | next | — | show face | back menu | — |
| HELD offers | prev | — | back menu | next | — | pick → home | back menu | — |
| FACE (totals/nearby/day/help view) | — | — | back parent | — | — | — | back parent | — |
| REST_SELECT | REST | — | cancel home | BREAK | — | — | cancel home | — |
| REST_SPAN list | prev | — | cancel home | next | — | start rest → home | cancel home | — |
| DAY_CLOSE confirm | — | — | back parent | — | — | close → locked | back parent | — |
| LOCKED (day closed) | — | — | — | — | — | — | — | reopen home |
| NO LOG fault face | — | — | — | — | — | — | — | — |

\* wake press consumed, never a punch. † falls through to the
punch layer; the transient face never gates a punch (D-24/D-29).
NO LOG: gestures no longer punch invisibly under the fault face;
plug in USB is the only next act, as the face says.

## Dead-end audit

Test `test_ui.c` walks both-single from every navigation mode and
asserts home is reached in ≤5 steps; cursor restoration and each
layer path are asserted end-to-end. Intentional non-exits, not
dead ends: START (both-hold only), LOCKED (both-hold reopens;
reopen-as-reported-mark still owed), SLEEP (any press wakes),
NO LOG (USB). Known owed: BLE radio driver, archive partition
truncate automation, real `b` mark (visual-trials). `APP_HOME` enum value is legacy and
unreachable.

Faces: 51. Reachable in app flow: 47 of 51. Built-only:
START_AUTO, MAKE_LOG (superseded by GENESIS ceremony),
NEARBY_LOOKING, NEARBY_ASK (ask goes direct from NEARBY_ONE).
Launch variants wired at boot (GENESIS/LOG_MADE/POWER_BACK/
ARCHIVED/UPDATED/WAKE); NEARBY_ASKED surfaces via radio
callback in app_tick.
See docs/12-fullest-expression.md for honest partials.

Tests: `make test-all` green — core 20, port 30,
characterization 6, journal-grid 47, crash-flood 1,576 cases /
14,067 checks 0 findings, flash 34, ui 1,360 checks, tools pass.
Firmware compile/flash on tpad still owed; judge on device
whether both-single → menu → CODE is fast enough after a punch.
