# Kernel primitives rehearsal — what must be encoded, what lenses derive

Date: 2026-12-29. Status: **exploration / proposal, not adopted design.**
Companions: TIME-LENSES-STOCKTAKE.md, MASTER-LENS-EXPLORATION.md.

## The test for kernel membership

A thing must be encoded in the kernel (in the act/log itself) if any of:

1. **It cannot be reconstructed later.** Occurrence time, stratum, who acted
   under what grant — if not recorded at the moment, no fold can invent it
   honestly.
2. **Legality depends on it.** The kernel judges each act against folded
   state; whatever the judgement reads must be in the log.
3. **Replay determinism depends on it.** Two Babbs folding the same log must
   reach the same world; anything that changes the fold must be explicit.

Everything else is a lens: derived, disposable, recomputable, method-declared.

## The primitives

1. **Genesis** — the birth act: this Babb, this person, purpose, horizon,
   pace, initial kinds, initial grants. Why: the world must create itself
   from a stated beginning; horizon/pace are declared intention every later
   pace judgement reads. Lenses: Gantt (plan vs horizon), Board (age of
   the world), Regeneration (the state that adapts starts here).
2. **Act** — the unit: verb/position, phase (begin/end and kin), roles
   (who acts, on what, for whom, where), stratum. Why: acts create things,
   grants, kinds; roles derive ownership and authority; phase makes
   duration a pair of boundaries. Lenses: all — every wheel reads acts.
3. **Principal** — who may act: human, Babb, device, borrowed model, each
   with identity in the log. Why: authority and attribution cannot be
   reconstructed; a model's act must never read as the human's. Lenses:
   Board (whose spans are open), Erlang (whose queue), audit via Burroughs.
4. **Kind** — declared vocabulary with unit and axes; undeclared kinds
   refuse. Why: work/break/related, task/note/resource must be declared by
   the world, not hardcoded by the kernel, or countless devices means
   countless kernels. Lenses: Hollerith (kind axis), Pacioli (book per
   kind), Dey (richness across kinds).
5. **Grant** — scoped, revocable authority: who may do what, where, until
   when; absence never a wildcard; one named grant covers an act. Why:
   legality itself. Lenses: Board (liveness of authority), Gantt (grant
   windows vs plan), security audit.
6. **Time coordinates** — per act: sequence position, monotonic tick, boot
   identity, occurrence vs commit where they differ. Why: duration,
   ordering, and honesty about gaps all die without them; wall time is
   never a primitive, only anchored estimates. Lenses: Bundy (duration),
   Burroughs (order), Cooper (local projection needs anchors), Lamport
   ordering across devices.
7. **Anchor** — explicit act tying monotonic counting to wall time with
   source and uncertainty; only anchors move authority time; withdrawn
   anchors mark dependents unsupported, never rewrite them. Why: expiry,
   validity, and day boundaries need a stated clock. Lenses: Cooper
   (dial), Sessions (day joints), Shewhart (series on a stated axis).
8. **Stratum** — enacted / reported / projected, stored and checked;
   promotion only by enacted act with authority. Why: punched, reported,
   and planned time must never blend; a reported grant is not authority.
   Lenses: Gantt (projected vs enacted), Bundy (reported intervals),
   Pacioli (books per stratum).
9. **Disposition** — every begin ends, suspends, or is interrupted, by an
   act; open is a state, not an assumption of still-working; suspension
   distinct from closure. Why: the fold must know what is open and why.
   Lenses: Board (open spans), Erlang (open waits), Sessions (joints).
10. **Correction** — append-only supersession: compensating acts citing
    what they correct; canonical bytes immutable; derivation in side
    records keyed by digest. Why: honesty over time; the tape never
    rewrites. Lenses: Pacioli (compensating entries), Baldwin (deltas),
    Burroughs (traceability).
11. **Seal / integrity** — chain hash over acts; refusal journal. Why:
    reconcile and trust between Babbs; a refused act is evidence too.
    Lenses: Baldwin (shared prefix proof), Lovelace (attributed output).

## What must NOT be in the kernel

Totals and balances (Pacioli folds them), inferred sessions (Sessions
derives, labelled), rates and texture (Felt/Dey), day shape (Cooper),
liveness verdicts (Board reads heartbeat evidence), variation judgements
(Shewhart needs a baseline), adaptive state (Regeneration), classification
names (kinds are declared), display, character, voice, model prompts.
Each fails all three tests: reconstructible, legality-free, fold-neutral.
Encoding any of them in the kernel would freeze a View into law.

## How lenses pull and combine

Every lens reads the same primitives and declares method + version:
Burroughs reads sequence; Frick reads phase/roles as state pairs; Bundy
reads boundary pairs + time coordinates; Sessions reads Bundy output +
declared gap; Hollerith reads kinds × time bins; Pacioli reads signed legs
per kind/stratum; Felt/Dey read counts over anchored windows; Cooper reads
anchors + timezone; Board reads dispositions at an evaluation time; Gantt
reads projected vs enacted strata; Erlang reads queue entry/exit acts;
Shewhart reads a Felt/Grant series against baseline; Baldwin reads tape
prefixes; Grant derives series from any wheel; Regeneration, eventually,
reads months of Dey/Shewhart. Combination is composition of folds with
declared methods — gearing, not new primitives. If a combination seems to
need a new primitive, apply the three tests; usually it needs a declared
kind or a better method.
