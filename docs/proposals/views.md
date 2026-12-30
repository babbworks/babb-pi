# View catalogue

2026-12-30. **Proposal, drafted by Claude at Morgen's request. Nothing here is adopted.**

A **lens** is a stated way of reading the log. A **view** is a screen that shows one.
An **act** screen writes an entry. A **device** screen controls the device and leaves
the log alone. A screen is one of the three.

Status: **now** = in the plain prototype (`device/proto-plain`); **earlier** = in the
previous firmware (`device/firmware`, pictured in `captures/interface-study-2026-12-29`,
not on the device today); **drafted** = written about, not built; **parked** = waiting
for a stated reason.

Lenses come from [`time-lenses-stocktake.md`](time-lenses-stocktake.md) and
[`master-lens-exploration.md`](master-lens-exploration.md). "History needed" is my
estimate except where those documents give a trigger.

## Views (read only)

| View | Question it answers | Lens | History needed | Status |
|---|---|---|---|---|
| Home dots | What is open now? | Board | one entry | now |
| Today total | How long today? | Bundy, run time, window from midnight | one day | now, earlier |
| Record list and record | What happened, in order? | Burroughs, Bundy | a few records | now, earlier (today's history) |
| Signed terms | What did I open this log with? | none: the opening itself | none | now |
| Room left | How much fits? | none: a count | none | now |
| By code | Where did the time go? | Hollerith, one axis | some tagged days | earlier |
| Combo | Which kinds and codes go together? | Hollerith | some tagged weeks | earlier |
| This week | How long this week? | Bundy, week window | one week | earlier |
| Board with age | What is open, since when, and is it still true? | Board | one entry; heartbeat undecided | drafted |
| Suggested sessions | Which stretches belong together? | Sessions | several days | drafted |
| Day shape | When in the day do I work? | Cooper | weeks, and a trusted clock | drafted |
| Waiting and working | How long did it wait to start? | Erlang | tasks in the log | drafted |
| Pace | Am I keeping the pace I declared? | Gantt with horizon | plans, and part of a horizon | drafted |
| Matrix and differences | What changed across months? | Hollerith, Baldwin, Grant | months | parked: no history yet |
| Is this usual? | Is this week out of line? | Shewhart | a baseline | parked: owner has not asked |
| Fragmentation | How broken up is my time? | Dey, Felt | weeks | parked: owner has not asked |
| Longer adaptation | How has my work changed Babb? | Regeneration | long | parked: not yet defined |

## Acts (write)

| Screen | Writes | Status |
|---|---|---|
| Punch in, out, pause, resume | enacted marks | now, earlier |
| Choose kind: work, teach, learn | the kind on a begin | now |
| Told time (minutes earlier) | a reported time | now (needs the form in `full-time-logging.md`) |
| Tag with a code; make a new code | a facet; a code | earlier |
| Lap | an end and a begin together | earlier |
| Rest or break, with a span | a pause, with or without a span | earlier |
| Add a missed punch | a reported record | earlier |
| Fix a code | a later entry citing the first | earlier |
| Close and reopen the day | a day boundary | earlier; session and day still undecided |
| Name and sign (genesis) | the opening | now |
| Set the clock | an anchor | wanted, not built (only from the host) |
| Correct a record (start, end, kind; was and now before saving) | a later entry | built in the prototype |

## Device (not in the log)

| Screen | Status |
|---|---|
| Lock, sleep, dim | now, earlier |
| Help, legend, gestures | earlier |
| Export | earlier |
| Menu ring | now; it mixes views and device controls, to be redrawn |

## What a new entry states

The question; act, view or device; the lens and its method; the history it needs
before it means anything; its status. A view that shows a number also names what it
measures, the window, and anything it could not place.

## Open before some views can be honest

- **Session and day:** what "today" is (stocktake question 1; FND-007).
- **Measures:** with overlapping time, run time, actor time and wall coverage differ.
- **Heartbeat:** whether "still working" is evidence or only an unclosed begin.
- **Pace:** whether Babb compares actual with declared pace at all.
