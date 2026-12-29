# Babb — working statement: primitives, concurrency, and birth

Date: 2026-12-29. Status: **working statement, owner-affirmed direction,
not adopted design.** Morgen affirmed 2026-12-29: punched, reported, and
planned time all accepted (reported time to make up for a missed punch);
the three primitives and the one expression "look good." Concurrency of
intervals is expected to arrive quickly — project time with task time,
multiple tasks in a week, combinations in the dozens or hundreds — and
this statement says how we are ready for it, and where everything lives
in a Babb birth that relies on STREAM as a main part of its essence.

## The three primitives and the one expression

1. **The Mark** — a boundary act with identity, phase, stratum
   (punched / reported / planned), and declared kind. Duration is paired
   marks; there is no interval object, only marks and what the fold sees
   between them. Classification, strata, session, and lifecycle are
   fields and citations of marks, not separate systems.
2. **The Coordinate** — not a timestamp but a tuple: monotonic tick, boot
   identity, and anchors tying tick to wall time, each anchor with
   source, uncertainty, and validity. Occurrence is the mark's
   coordinate; authority is anchor validity; evaluation instant and
   report window belong to the question, not the record.
3. **The Declared Fold** — every answer is a fold over a named log
   prefix, by a named method, over a named window, at a named
   evaluation instant. Measures are methods; open spans are what a fold
   sees when a begin has no end in the prefix; disposition accounting
   (intervals + open + excluded = begins) is the fold's checksum.

**Answer = Fold(prefix, method, window, evaluation) over Marks at
Coordinates, where duration = end.tick − begin.tick, valid only within
stated coordinate quality.**

The thirteen essentials are the test suite these three must pass.
Horizon/pace and the daily beat are compositions (initiation annotation,
scheduled fold, recurring anchor), living in profile and character, not
kernel.

## Concurrency: how we are ready

We start non-concurrent — one interval at a time on one device — but
nothing in the primitives assumes that. Readiness, mechanism by
mechanism:

- **Intervals are sets, not slots.** A mark pair defines a half-open set
  `[begin, end)` on a coordinate line. Sets overlap, nest, and abut
  without special cases. Project time containing task time is nesting;
  two tasks in an afternoon is overlap; back-to-back is abutting. The
  record never needs a "currently running" singleton — that is a View
  convenience on a small screen, not a law. The prototype's one-interval
  assumption must not be baked into the journal.
- **Concurrency is answered by named measures, never one number.**
  Run time (sum of runs; double-counts overlap on purpose), actor time
  (union per actor; a person cannot live two hours in one), wall
  coverage (union across actors), peak concurrency (how deep the stack
  got). Project + task example: project run 3h, tasks inside it 1h +
  1.5h overlapping 30m → run 5.5h, actor 3h, coverage 3h, peak 3. Each
  is a different honest answer to a different question; the method name
  travels with the number.
- **Allocation is a declared method, not a record.** When overlapping
  intervals must split a total (billing, effort shares), the split rule
  — equal, priority, declared weights — is a fold method with its basis
  shown. The marks themselves are never rewritten to make totals tidy.
- **Strata keep concurrency honest.** A planned interval overlapping a
  punched one is not double time; methods state which strata they
  include. Reported intervals (missed punches made up after the fact)
  are accepted and labelled; a reported interval overlapping a punched
  one is shown as the anomaly it may be, not silently merged.
- **Incomparable coordinates refuse, they don't guess.** Intervals from
  different boots, devices, or anchor qualities overlap only where
  coordinates are comparable within stated uncertainty. Where they are
  not, the fold reports incomparability with source addresses. This is
  what makes dozens-to-hundreds of intervals from many Babbs tractable:
  the fold is a sweep over sorted boundaries (linearithmic), and its
  hard cases are named, not hidden.
- **Scale lives in the fold, not the device.** The T-QT Pro shows the
  top of the stack and today's measures; the full hundred-interval fold
  runs wherever compute is — host, phone, borrowed model — over the
  same prefix, giving the same answer. Scarcity is rendering, not
  truth.

## Where everything lives in a Babb birth

A Babb birth relies on STREAM as a main part of its essence: Babb does
not invent its physics. The division of residence:

- **In STREAM (inherited law, unchanged):** the two-layer constitution,
  the 128 and monoid addresses, act phases and roles, kind declaration,
  grant discipline (absence never wildcard), strata, suspension versus
  closure, kernel-baked accounting, canonical form and seals, anchor
  discipline, profiles, Reader, conformance gate. Divergence is a named
  declared break or a refusal; there is no third option.
- **In the genesis (the birth act itself):** this Babb, this person,
  purpose, horizon, pace; the initial kind declarations (the four
  primitives — tasks, notes, time, resources — and the first time kinds
  WORK / RELATED / BREAK); initial grants (human, this device, model
  reported/projected by default); the Babb profile selection. Genesis
  is where declarations live, so a later reader knows under what
  vocabulary every mark was made.
- **In the log (marks at coordinates):** every begin, end, anchor,
  correction, grant change, session declaration. Append-only; canonical
  bytes immutable; identity is the submitted-bytes digest. The log is
  the Babb — devices and models are interchangeable witnesses to it.
- **In the method registry (declared folds):** Bundy measures, Board,
  Sessions suggestions, day-shape, pace-against-horizon, allocation
  rules — each method versioned, each answer naming prefix, method,
  window, evaluation. Lenses live here, derived and disposable.
- **In the device port:** tick, boot identity, buttons and gesture
  occurrence, display, flash, battery and sleep states, USB anchor
  ritual. The port witnesses and renders; it decides nothing about
  meaning. Countless device kinds, one essence.
- **Proposed back to STREAM (labelled proposals, not law):** device
  time tiers T0–T3, pocket power states, gesture occurrence versus
  commit, flash capacity and sealed-prefix pruning, physical possession
  as root-trust evidence.

## How we go forward

1. Genesis + log + fold kernel first, under gen-spec-2 law, Babb
   profile declared at birth. Concurrency-ready record shape from the
   first mark, even while the first device runs one interval at a time.
2. Bundy clock as first View: punched, reported, and planned strata
   from the start; named measures; disposition accounting visible.
3. T-QT Pro port: pocketable, sleep- and drift-honest coordinates,
   anchor ritual on charge/USB.
4. Second Babb and reconcile: many boards, contact, comparable
   coordinates across devices; concurrency across Babbs, not just
   within one.
5. Character and borrowed model last: the daily beat, reflection
   against horizon and pace, voice — compositions over the three
   primitives, never substitutes for them.

Open owner decisions remain queued in the weld (board topology first;
record format deferred). This statement affirms direction; it adopts
nothing.
