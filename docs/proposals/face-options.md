# Face options: looks and pulses

Status: proposal and working list. Names and the set itself are provisional; they
are to be shaped by user research and bench measurement. **No power figures have
been measured yet.**

## Looks (the two circles)

| Look | What it says | Note |
|---|---|---|
| LEFT EDGE (default) | kind on the left band | band is free for one other thing |
| BOTH EDGES | kind on both bands | strongest kind signal |
| DIGITS | kind in the numbers | bands stay free |
| SKY 24 | SIMULATED weather, whole day | midnight at top |
| SKY 12 | SIMULATED weather, next 12 h | bead moves like an hour hand |
| SOLID | the filled circle is the kind | the earlier form |

## Pulses (how a second shows)

| Pulse | Redraws per second | Shows while paused |
|---|---|---|
| ICON BEAT (default) | 2 | beside a coloured rest or break ring |
| ICON SWELL | 20 | beside a coloured rest or break ring |
| RING | 20 | yes (not on SKY looks) |
| COLON | 20 | yes |
| TIP | 20 | no |
| DOT | 20 | yes |
| NONE | 2 | no |

The minute band steps once a second whatever the pulse, so NONE still moves.

## While paused

With a rest length or a break, the right ring is coloured (amber, green) and the
kind icon stays. With a length the line is the return time (`TO 07:52`); a break
with no length shows the time elapsed. Without either, the ring is grey and
the line reads `REST mm:ss`. Relying on colour alone is weak in sunlight and for
colour-blind users; test this.

## What the bench has to answer

- The T-QT Pro screen is a backlit LCD, so dark pixels are not expected to save
  power. Backlight level and on-time are expected to dominate. Both need measuring.
- Cost of 20 against 2 redraws per second, with and without CPU light sleep.
- Lowest backlight at which the face is readable, indoors and in sun.
- Whether a once-a-second beat is noticed, or distracts.
- Extreme use: which face a person can read gloved, moving, or at a glance.

Serial `e` reports the look, pulse, redraw count and uptime.

## Open

- Today's device keeps the screen lit for testing; the shipped sleep rule is undecided.
- Synthesis: whether looks and pulses become a few named profiles (for example a
  full one and a low-power one) instead of two separate lists.
