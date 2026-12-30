# Plain logic and levels of UI

2026-12-29. **Proposal and experiment, drafted by Claude for Morgen. Nothing here is
adopted.** It takes no account of current screens. It follows D-39, D-40 and D-41 and
`time-state-table.md`.

## Two switches

| OPEN (begun, not ended) | AWAY (meaning to return) | You are |
|---|---|---|
| 0 | - | **OUT** |
| 1 | 0 | **IN** |
| 1 | 1 | **PAUSED** |

The two switches are STREAM's two distinctions: OPEN is phase (begin, end) and AWAY is
direction (`RESUME`, `SUSPEND`). So there are two ways of going out: **OUT** ends it,
**PAUSE** steps out of it.

## Three control sets

Each offers two direct actions. `A` changes whether you are inside; `B` is the other one.

| You are | A | B |
|---|---|---|
| OUT | IN | kind |
| IN | OUT | PAUSE |
| PAUSED | BACK | OUT |

- **Something paused while you are IN** adds no new set: the controls are those of IN,
  with a mark that something is waiting. Pressing OUT brings you to PAUSED.
- **A break** is PAUSED with a span. **A rest** is PAUSED. Neither adds a set.
- **Not yet placed:** switch straight to something else, start something new while
  paused, name, note, correct, recall, confirm.

## Kind of punch

Morgen's idea (2026-12-29): "keep the circle at nearly maximum size and show icons inside
it when user selects right button", cycling on each click, "with the pure hollow circle
being work", "mainly for TEACH and LEARN".

When out, `B` cycles work (plain circle), TEACH, LEARN, then work again. `A` punches in
with what is shown, and the filled circle keeps the icon. Cycling records nothing.

Icons, from Muse (passed on by Morgen): LEARN is a stepped wedge pointing down, blue;
TEACH a stepped wedge pointing up, purple. Shape alone tells them apart. Proposed:
after punching out the circle returns to plain, so work is always one press. This would
replace D-23's double press for LEARN and hold for TEACH.

## Hold screen

Held, the buttons record nothing. Pressing and holding both opens to the state mark
(D-42): `○` when out, from which `A` punches in. As read here, it opens to `●` or `‖`
when those are the state. D-23 had proposed "both hold" for session end or lock.

## Words and marks

| Word | Mark |
|---|---|
| OUT (state) | `○` |
| IN | `●` |
| PAUSED | `‖` |
| something waiting | `+` |

## Levels

Each level shows the same logic. A higher level adds explanation, never new states.

| Level | Shows | Example while in | For |
|---|---|---|---|
| 0 | nothing; screen off | | last reserve |
| 1 | the mark, briefly | `●` | low power |
| 2 | mark and the two actions | `● / A OUT / B PAUSE` | plain use |
| 3 | plus name and time | `● G-07 0:41 / A OUT / B PAUSE` | normal |
| 4 | lists, totals, correction, confirmation | on a host or larger screen | review |

## Power

The T-QT Pro has a backlit IPS LCD, so black pixels and short words save little. What
saves power is the backlight being off or dim, and the processor sleeping. Levels 0 to
2 must therefore differ in **how long and how brightly** the screen is lit, not only in
what is drawn. From an earlier reading of the firmware, it does neither yet. No current
draw has been measured.

## Open

1. When does the hold engage: by itself after the screen goes dark, or only when asked?
2. What feedback, if any, confirms a press at level 0?
3. Where the actions not yet placed go.
4. Left in or paused overnight: nothing ends by itself, so how is it put right?
