# The master lens — a little mechanical machine that processes time

Date: 2026-12-29 (just after midnight). Status: **exploration, not adopted
design.** Morgen's vision, in his words: "a kind of master lens that's based
around time where we integrate all of it into a glorious little mechanical
machine that processes time within a system." This note explores how each of
the sixteen lens families contributes to that machine and how they combine,
in early foundational work for Babb. Companion: TIME-LENSES-STOCKTAKE.md.

## The machine, in one picture

Acts enter on a tape. Each lens is a wheel or station the tape passes
through; each station is a fold — a reproducible computation over the log —
and no station writes back into the tape. The machine's product is not data;
it is *time made legible*: duration, now, rate, shape, balance, plan,
waiting, variation. The Bundy escapement is the heart because duration is
the one quantity the machine witnesses itself; everything else is gearing
hung off that heartbeat.

Pipeline order (each stage feeds the next, all are Views over one log):

tape (Burroughs) → state (Frick) → intervals (Bundy) → grouping (Sessions)
→ grid (Hollerith) → books (Pacioli) → rate/texture (Felt, Dey) → dial
(Cooper) → now (Board) → plan (Gantt) → queues (Erlang) → governor
(Shewhart) → differentials (Baldwin, Grant) → flywheel (Regeneration)

## Each wheel: contribution and combination

### The heart
- **Bundy — the escapement.** Paired boundary acts make duration. Every
  other wheel ultimately gears off intervals: totals, rates, shapes, books.
  Early foundation: in the kernel's act vocabulary (begin/end, disposition
  for every begin), first View on device. Combines with everything; pairs
  especially with Board (open intervals), Pacioli (durations as book
  entries), Cooper (intervals projected on the day dial).

### The tape and the state
- **Burroughs — the tape.** Ordered listing with source addresses; journal
  order vs occurrence order declared, never conflated. Early: the log
  itself and its replay; the audit trail every other wheel cites. Combines
  as the substrate — any lens output should be traceable to tape positions.
- **Frick — the state register.** Before/after pairs; a thing's transition
  history. Early: how tasks, classifications, and Babb's own mode change
  state inside the log. Combines with Bundy (an interval is a state held
  for a duration) and Baldwin (state diffs across versions).

### Grouping and gridding
- **Sessions — the clutch.** Inferred groups split at a declared gap,
  labelled inferred, never confused with punched spans. Early: session/day
  totals on device; declared vs suggested sessions is an open owner
  question. Combines with Cooper (sessions give the day its joints) and
  Dey (fragmentation is sessions seen at fine grain).
- **Hollerith — the census grid.** Time-by-object matrix, cells keeping
  event references. Early: mostly parked until months of intervals exist;
  but its principle — declared bins, declared axes — should shape how we
  store projections from day one. Combines with Pacioli (grid cells sum to
  book balances) and Felt (grid density is a rate).

### The books
- **Pacioli — the ledger.** Signed quantities per book/account/unit;
  durations kept with accounting honesty, corrections as compensating
  entries, books that must balance or say why not. Early: totals as folds
  with cross-legs, never stored counters. Combines with Bundy (time as a
  book), Gantt (planned vs actual as two books), Erlang (waiting as a
  balance owed).

### Rate and texture
- **Felt — the tachometer.** Quantity per unit time; count, first
  difference, and measured rate as distinct methods. Early: pace display —
  how fast time is being spent in a classification. Combines with Dey
  (Felt is Dey's simplest instrument) and Shewhart (rate against baseline).
- **Dey — the texture gauge.** Rate, richness, entropy, fragmentation over
  sampled signal with declared cadence and gaps. Early: gentle fragmentation
  signal only; entropy parked. Combines with Sessions (fragmentation =
  many short sessions), Cooper (texture around the dial), Board (texture
  of now).

### The dial and the now
- **Cooper — the dial.** Polar projection by local time; the shape of a
  day. Early: the device's day-shape View; timezone and repeated-hour
  handling declared. Combines with Bundy (intervals on the dial), Dey
  (intensity around the dial), Sessions (joints on the dial).
- **Board — the now-hand.** Open spans at an explicit evaluation time,
  heartbeat age, liveness with its own evidence. Early: Pocket Board —
  what is open, since when, is Babb alive. Combines with Bundy (open
  intervals), Erlang (open waits), Pulse (heartbeat as evidence).

### Plan, queue, governor
- **Gantt — the plan cam.** Commitments vs outcomes, plan versions,
  evidence linking actual to plan. Early: pace against horizon — declared
  intention beside witnessed duration, strata never blended. Combines with
  Pacioli (two books), Bundy (actuals), horizon/pace from genesis.
- **Erlang — the queue.** Occupancy, waiting vs working, open waits.
  Early: waiting as a first-class classification beside work/break/related;
  fleet queueing parked. Combines with Board (open waits), Gilbreth delay
  categories, Pacioli (waiting balance).
- **Shewhart — the governor.** Variation against declared baseline and
  control limits. Early: parked until a baseline exists; its discipline —
  no judgement without a stated baseline — applies from day one. Combines
  with Felt/Dey (rate series judged) and Grant (derived series).

### Differentials and flywheel
- **Baldwin — the differential.** Version comparison, concurrent updates
  from a shared base, reversible structural deltas. Early: reconcile
  between Babbs — two logs, shared prefix, divergent suffixes. Combines
  with Frick (state diffs) and Burroughs (tape positions as addresses).
- **Grant — the change gears.** Derived metrics over declared grids:
  counts, second differences, formulas with units and boundary values.
  Early: any derived number Babb shows declares its method. Combines as
  the general gearing any lens can borrow.
- **Regeneration — the flywheel.** Longitudinal adaptive state; Babb
  changed by accumulated history. Early: parked until constructs are
  qualified; the flywheel must not import undefined behaviour into the
  foundation. Combines, eventually, with Dey (texture over months) and
  Shewhart (baseline that learns).

### Related evidence, as materials
Babbage: store/computation split — log vs fold. Lovelace: deterministic
computation, attributed publication — every View cites its method.
Gilbreths: elemental acts, delay categories — classification vocabulary.
Shannon: entropy, encoding economy. Lamport: ordering across recorders —
reconcile without a master clock.

## What the master lens is, mechanically

Not sixteen features. One machine with one tape, one escapement, and
stations that can be engaged or disengaged per device resolution: the
T-QT Pro engages Bundy, Board, Sessions, Cooper in miniature; a host Babb
engages Hollerith, Dey, Shewhart over months of tape; both are the same
machine at different resolutions, folding the same log. A lens is engaged
by declaring its method and version; its output carries source addresses
back to the tape. That is the integration: shared tape, shared escapement,
declared gearing.

## Early foundational sequence this suggests

1. Tape + escapement + state (Burroughs, Bundy, Frick) in the kernel act
   vocabulary; genesis declares horizon/pace.
2. Now-hand + clutch + dial (Board, Sessions, Cooper) as first device
   Views; ledger discipline (Pacioli) in how totals fold.
3. Tachometer + plan cam + queue (Felt, Gantt, Erlang) as pace, intention,
   waiting become visible.
4. Differential (Baldwin) when the second Babb arrives; grid, texture,
   governor, flywheel (Hollerith, Dey, Shewhart, Regeneration) as history
   accumulates — engaged by evidence, not by ambition.
