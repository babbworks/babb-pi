# Extending the large-icon screens

2026-12-30. **Proposal, drafted by Claude for Morgen. Nothing here is adopted.** Sheet:
`captures/ui-levels-2026-12-29/extension.png`. Builds on `ui-levels.md`.

## Stock of what is needed

| How often | Need | Where it goes |
|---|---|---|
| many times a day | in, out, pause, back | A and B, directly |
| some days | work, teach, learn | B before punching in |
| some days | name, note, break, switch, start another | hold B: about this one |
| daily or less | today's total, confirm reports, correct, set clock | hold A: the record |
| rarely, or needs typing | note text, choosing times, history, sync, grants, tasks, money | a host |
| never a menu | unset clock, left in since an earlier day, storage full, low power | shown on the state screen |

Not placed: `related` work (no icon), choosing among several paused items, the day
boundary, projected assemblies.

## One grammar

Every list is a ring of single large icons. **B turns, A takes.** The word on A's tab
is what taking it does. Turning past the last item returns to where you were, and so
does a short wait. Choosing a kind already works this way.

## Icon rules

Adapted from the STREAM tablet lab's glyph rules: one shape means one thing; shapes
read in one colour at small size; colour only repeats what shape says. Icons sit on a
7 by 7 grid, the grid Muse's wedges use.

## Raw level

From the STREAM v0.1b lab: the first header cell is the position (raised dots are its
bits), the second says whether it opens or closes and which roles are present. A punch
is then two large cells, drawable with circles. A recalled time differs from an enacted
one by a single dot, bottom left. Kind is not in the header, so these cells do not show
work, teach or learn. The header belongs to v0.1b; gen-spec-2 has not adopted it. This
is a view for learning and checking, not for daily use.

## Open

1. Is holding B and holding A a good enough way into the two rings?
2. Which of the items in the rings are needed for a first try?
3. Do the icons read without their words?

## The two-dot mark (Morgen's idea, 2026-12-30)

Two touching dots. In Morgen's words: two empty is out, left filled is clocked in, both
filled is a punched in and out record. Lists show record types with them, and the pair at
the top of a list filters it. Sheet: `captures/ui-levels-2026-12-29/two-dots.png`.

Claude's readings, not adopted:
- Left dot = started, right dot = ended. STREAM's header already has these as two
  separate bits, opens and closes.
- That gives a fourth shape, empty then filled: an end with no start, needing a fix.
- The T-QT has no touch screen, so a button steps the filter (drawn as `SHOW`).
- `ALL` is spelled out, because two empty dots already means something.
- Open: what two empty dots means as a list row (perhaps named or noted, no time yet),
  and how paused is shown.

### Study (Claude, not adopted)

Morgen affirmed the two dots as a very good direction and asked for this study.
Sheet: `captures/ui-levels-2026-12-29/two-dots-study.png`.

1. **Buttons under dots.** A starts, B ends. Out: A in, B kind. In: A pause, B out.
   Paused: A back, B out. B is then always out, and pressing A twice no longer makes a
   zero-length record. This swaps A and B while in, compared with the prototype.
2. **Three fills.** Empty, not there. Solid, punched. Ring with a core, told later.
   Each end has its own fill, since often only one end was forgotten.
3. **Pause** sits inside the empty end dot.
4. **Times** fit under their own dot (58 px in 64). An empty dot has no time.
5. **A day** is a set of pairs: no gap within a pair, a gap between pairs.
6. **Plain text** can carry it: ○○ ●○ ●● ●◉, in logs and on a host.

Decided (D-44): a confirmed told time keeps its core. Open: is the core readable at list size (16 px) on the panel? Where does kind sit, in
the start dot or beside the pair?
