# Timing from STREAM

Proposal, 2026-12-30. Nothing here is adopted. Probe: `timing-probe.py`
(reference kernel, gen-spec-2).

## The rule underneath

A verb has no duration, and nothing expires by itself. Time enters only through
anchors (spec 9); whoever notices that something is due writes an act ("clock is
an actor", spec 12.1). On a lone device, the device notices and asks, and the
person confirms. The working statement already places the daily beat and pace in
profile and character, not in the kernel.

## Where time can come in

| Dial | STREAM | On the device |
|---|---|---|
| Interval | phase begin / end, keyed | a stretch (built) |
| Heartbeat | phase sample, posts nothing | "still working?" |
| Said after | reported twin (+64) | told times, correction (built) |
| Intended | projected stratum | a planned stretch, dotted ring |
| Open, awaiting | pending bit M, closed once by D | a timer's life |
| Container | board horizon and deadline | a project that runs out |
| Pause rule | suspend-while-holding / -consuming | focus timer / real deadline |

## Open and close pairs

Each was opened, then closed once; a second close refused 602 (tried on one pair).

| Pair | Possible use | Alone? |
|---|---|---|
| REHEARSE 48 / MOTHBALL 49 | next up, called off | yes |
| REQUEST 20 / EXPIRE 21 | something asked that lapses | yes |
| AIM 114 / CONDEMN 115 | today's aim, dropped | yes |
| TRY 112 / PARK 113 | a timed attempt, parked | yes |
| RESERVE 22 / BUDGET 23 | hours held | yes |
| APPLY 52 / LAPSE 53 | a rule in force, lapsing | yes |
| ASK 84 / VOID 85 | a question withdrawn | yes |
| BOOK 120 / RELINQUISH 121 | a slot | needs another |
| QUERY 94 / REMIND 95 | a reminder | needs another |
| RECOMMEND 90 / RESCHEDULE 91 | a proposed new time | needs another |

The names are labels: the spec says a verb's connotation adds no effect. Not
tested: what completes a pending act as fulfilled rather than called off.

## Board deadlines

A child board with a bounded horizon refused a new punch after its deadline
(705) and still accepted a reported account. The suspension mode, chosen once at
opening, decides whether pausing stops that clock.

## Already decided or declared

- D-27: REST may carry a stated span.
- D-28: a declared day boundary.
- Genesis on the device declared pace slow, a one-year review and
  suspend-while-holding. No screen uses them yet.
- Open: the daily shape (open-questions; three moments is only a candidate).

## Suggested order

1. Still working: after a set length, ask. Yes writes a sample, no opens the
   told-end step.
2. Rest span: choose minutes at pause, a ring drains.
3. Aim for the day.
4. Planned stretch with an alarm, confirmed into a punch.
5. A project with a deadline (needs child boards).

Device limits: no sound, so a timer can only light the screen; it needs the
clock, which is lost with power.
