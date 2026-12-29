# Interruption and boundary investigation — STREAM mechanisms, punch addresses, assembly-before-boundary

Date: 2026-12-29. Status: **side investigation, proposal/exploration,
nothing adopted, no decision made for Morgen.** Direction: selecting
REST shows regular REST or BREAK; these may all be interruptions, which
STREAM may already have; WAIT too? Single-writer sequencer looks okay
but is sensitive — user may select facets about an intended entry
*before* class/time are punched, an assembly awaiting its boundary.
The in/out boundary mark in STREAM — that set of verb addresses — to
be explored and fully fleshed out. Punching immediately not ruled out;
to be wrestled with.

Sources: gen-spec-2 adopted text + amendments (`bulk-holes-fix` copy,
§§2–4, 6, Appendix B); probe `probe-concurrency-classification/PROBE.md`;
working statement. Standing labels: **law** = gen-spec-2 adopted;
**staged decision** = D-18..D-23, owner-chosen, not yet in repo;
**proposal** = this document.

Terms: **position** = one of 128 verb addresses, coordinate
`c = 64F+32S+16M+8O+2R+D`. **Phase** = separate 2-bit field: sample 00,
end 01, begin 10, instant 11. **Relation R** = in/is/may/to. **D** =
direction bit. **M** = fact/possible bit. **Stratum** = enacted /
reported / projected strength of claim. **Assembly** = a prepared but
unpunched entry: class, facets, association selected, awaiting its
boundary mark.

---

## 1. Does STREAM have interruption?

**Short answer: no interruption concept by that name, and no INTERRUPT
verb in the 128 — but four mechanisms that between them cover the
territory, at four different altitudes.** This is evidence, not
absence: the word does not appear in gen-spec-2; what appears is
suspension, phase, pending situations, and typed absence. Morgen's
instinct is right that the territory is legislated; it is legislated
as *state and phase*, not as a class of time.

### 1.1 The four mechanisms (law)

1. **Suspension (board lifecycle, §4).** States open / suspended /
   closed / exhausted / severed. Suspension is distinct from closure
   and exhaustion; no resurrection. Mode declared at opening, exactly
   one of `suspend-while-consuming` (clock/horizon keeps running;
   resume may become illegal) or `suspend-while-holding` (horizon
   pauses; parent bears holding cost). This is interruption at board
   altitude: a whole world paused, with the clock-running versus
   clock-stopped question answered *at genesis, unchangeable by
   amend*. Note the resonance with pause-clock-running versus
   pause-clock-stopped — STREAM already forces that choice to be
   declared, just at board level.
2. **Phase (§2.2, §6.3).** Begin/end/sample/instant, strict in every
   stratum: end closes a live begin or refuses 603, even record-only.
   Sample posts nothing, consumes nothing — looking does not change
   the record. Interruption at interval altitude is phase structure:
   an interval interrupted is a begin whose end has not arrived, or
   an end-plus-begin pair (switch/lap).
3. **Pending situations (§2.8).** An accepted M=1,D=0 act in instant
   or begin phase derives a pending situation — a possible thing,
   live, claimable exactly once by a secondary act citing it.
   Interruption at possibility altitude: something begun in the
   possible frame, awaiting completion, expiry, or disposition at
   closure. This is the closest STREAM comes to "assembly awaiting
   boundary" (§3 below).
4. **Typed absence and gaps (§7.1).** Absence kinds incomparable, no
   catch-all; gap objects typed and digest-bound. Interruption as
   *missing evidence* — power loss, incomparable clocks — is a typed
   gap, never an invented interval.

Closure spectrum (§4.3) completes the picture: offer+accept/refuse,
direct carry-out under grant, scoped forced close with typed reason.
Ending something against its will is legislated; interrupting it
temporarily is suspension; interrupting an interval is phase.

### 1.2 Mapping Babb interruption family onto STREAM

Each: decomposition to position + phase + roles, or unmappable flag.
Verb names below are Appendix B positions; naming a position does not
make it Babb's chosen encoding — profile bridge records decide that,
with vectors. Fixture names must not become kernel verbs; these are
real positions, cited as candidates.

| Babb thing | STREAM decomposition | Standing |
| --- | --- | --- |
| PAUSE (clock stopped) | End WORK instance (phase end) + begin PAUSE-class span + resume as new instance citing predecessor. Candidate positions: PAUSE c97 (F1 S1 M0 O0 in D1) / ACT c96 pair; or SUSPEND c33 / RESUME c32 (in-relation, S=1) if pause is modelled as suspending the instance rather than ending it. The two encodings differ: end+begin says instance died and a successor was born; suspend/resume says instance lived through. Return-intent argues suspend/resume semantics. | Mappable, two candidate encodings, probe owed |
| PAUSE (clock running) | Nested span inside continuing WORK: begin/end pair citing parent run. NEST c16 (in, M=1,D=0, live) is the suggestive position; UNNEST c17 is secondary-only. Whether nested pause subtracts from work measure is fold method. | Mappable |
| REST (regular) | Begin/end span, class REST claimed at punch (D-18/D-19). No REST verb exists; class is kind/facet claim on a generic timed act, not a position. | Mappable as class, not verb |
| BREAK (REST + provided span) | REST span + provided-span facet (planned-stratum claim) + excess/unused by method (D-21). Sanctioned-by is a grant/authority fact: provided span under whose authority. | Mappable |
| WAIT | No WAIT verb. Waiting is a span whose cause is external: class/facet claim (reason: blocked-on) or Erlang queue state (declared, waiting-to-start). STREAM-side: pending situation (§2.8) is the structural cousin — a possible act awaiting its completing act. WAIT as primary remains profile-promotable (D-19). | Mappable as facet/pending; unmappable as verb |
| RELATED-nest | Nested begin/end inside WORK, or lap-nest. NEST c16 candidate as above. | Mappable |
| Interrupted (power loss) | Open span at boot + typed gap (§7.1) + disposition choice resume/close-as-interrupted. Never invented duration. | Mappable, law-backed |
| Handover | End by actor A + begin by actor B citing predecessor, succession link; or board contact if across Babbs. ASSIGN c124 / UNASSIGN c125 (secondary) are may-relation candidates for the authority side. | Mappable |

**Conclusion of §1:** interruption is not a STREAM class; it is what
suspension, phase, pending, and gap look like from the user's chair.
Babb's PAUSE/REST/BREAK/WAIT family is therefore *profile vocabulary
over STREAM mechanisms*, which is exactly where D-19 put it. Nothing
here forces revisiting D-19; §4 examines whether the family shape
suggests it anyway.

---

## 2. The in/out boundary mark: verb addresses fleshed out

### 2.1 What a punch is, in address terms

A punch is not one thing in the 128. It is a **tuple**: position
(verb address) + phase + roles + stratum + grant cited. The boundary
quality — in versus out — is carried primarily by **phase** (begin
10 / end 01), secondarily by **D** (direction within a verb pair),
and the *kind of boundary* by **relation R**:

- **R=in** — boundary of membership/enclosure: OPEN c0/SEAL c1,
  ADMIT c8/RELEASE c9, JOIN c72/LEAVE c73, ATTEND c104/DEPART c105,
  ACT c96/PAUSE c97, RESUME c32/SUSPEND c33, NEST c16.
- **R=is** — boundary of assertion/identity: CREATE c2/SUPERSEDE c3,
  START c98/FINISH c99, NOTE c74/WITHDRAW c75, DECLARE c18.
- **R=may** — boundary of permission: GRANT c12/REVOKE c13,
  AUTHORISE c4/SURRENDER c5, LOCK c37/UNLOCK c100, TRIP c101.
- **R=to** — boundary of quantity transfer: ACCEPT c6/SPEND c7,
  CREDIT c14/DISBURSE c15, RESERVE c22, LEARN c70/GIVE c71.

So "in/out" in STREAM is not a single axis. A worker punching in is
plausibly ATTEND (in), START (is), or ACT (in) in begin phase; the
profile bridge must choose, declare loss, and prove with vectors.
What is *not* optional: phase law. Whatever position carries the
punch, begin opens, end closes a live begin or refuses 603, sample
observes without posting, instant is a point act. **The boundary is
phase; the verb says what kind of boundary.**

### 2.2 D, M, and the secondary 32

- **D (direction)** pairs verbs: D=0 outward/creating direction,
  D=1 reversing/closing direction within the pair (OPEN/SEAL,
  START/FINISH, ACT/PAUSE, RESUME/SUSPEND — note RESUME is D=0,
  SUSPEND D=1: resuming is the forward direction, suspending the
  reversal, which matches return-intent semantics for PAUSE).
- **M (fact/possible)**: M=1 positions are the possible frame.
  M=1,D=0 acts derive pending situations; M=1,D=1 (32 positions)
  are **secondary-reachable, never initiable** (§2.8): usable only as
  generic `act`/`begin`/`end` citing a live pending antecedent at
  c−1, claiming it once. Direct initiation refuses 600.
- **Relevance to punching:** a punch must never be a secondary
  position initiated directly. But secondary structure is precisely
  "assembly awaiting completion": a possible-frame act (REQUEST c20,
  RESERVE c22, SCHEDULE c88, BOOK c120, STAGE c80) creates a pending
  situation; a later generic begin citing it claims it and opens the
  interval; end closes and consumes. Provided-span BREAK, planned
  spans, and pre-assembled entries all rhyme with this — §3.
- **F (frame/world)** and stratum tag are stored and checked;
  reported F=1 and projected F=0 secondary acts are record-only.
  Projected material never promotes (§6.2): crossing is a fresh
  enacted act citing the projection. This law directly shapes
  assembly design below.

### 2.3 Lap, switch, nest in address terms

- **Lap/instance**: end phase + begin phase, same tick, same class,
  succession citation. Atomic pair; failure semantics GS2-006/023.
- **Switch**: end A + begin B atomic, B cites A or goal.
- **Nest**: begin inside live parent without ending it; parent
  continues. Concurrency is native: intervals are sets.
- **Sample**: heartbeat, battery, timer display state — posts
  nothing. The REST countdown timer is sample/View, never a mark,
  until accept-end punches.
- **Instant**: point acts — anchor, note, accept-end confirmation
  where no interval opens.

---

## 3. Assembly awaiting boundary vs punch-immediately

### 3.1 The two shapes, honestly

**Shape P — punch immediately, pending tray after** (current
proposal): boundary mark written at press edge with class claimed
(D-18); facets/association selected after, each a citing assertion;
coordinator holds pending tray until selection window closes. Crash
loses only unmade selections. Weakness: association known *before*
the punch (next customer, next job already chosen) must still be
attached after, and a user who pre-stages entry details has nowhere
to put them except memory or paper.

**Shape A — assembly first, boundary last**: user selects class,
facets, association codes first — an assembly held in the
coordinator — then punches; the boundary mark lands with everything
attached, one atomic batch. Weakness: assembly held only in cache
dies with power; assembly written to log before boundary is a record
of something that has not happened, which strata must handle.

### 3.2 Projected-stratum assembly: the STREAM-native mechanism

Gen-spec-2 already legislates Shape A, in projected stratum:

1. Assembly is written as a **projected act** (plan): class, facets,
   association, intended boundary. It is in the log, durable,
   labelled projected, with no enacted effect (§6.1).
2. The punch is a **fresh enacted begin citing the projection** by
   digest (§6.2 crossing law). Projected never promotes; the enacted
   act is checked in full — authority, roles, phase — citation is
   provenance, not authority.
3. If the punch never comes, the projection stands as a plan that
   didn't happen — honest, foldable, expirable by profile rule.
   Planned time (owner-accepted) and assembly are the same mechanism
   at different horizons.
4. Secondary structure (§2.8) offers a stricter variant: M=1,D=0
   assembly act derives a pending situation; generic begin claims
   it once; end consumes. Single-use claiming is exactly
   assembly-then-boundary with kernel-enforced once-only semantics.

Costs: projected assemblies consume log space and grant uses if
enacted-form; abandoned assemblies accumulate and need expiry/
disposition rules; two records per punch where Shape P has one plus
facets. Benefits: pre-staging is durable, crash-safe, syncable
(assemble on phone, punch on device), and the boundary mark arrives
complete.

**Hybrid (recommended for wrestling, not decided):** both shapes,
one coordinator. Punch-immediately is the floor — a bare press always
works, existence secured. Assembly is an optional pre-stage: projected
act when the user prepares, cited by the punch when it comes; pending
tray after punch for facets chosen late. The coordinator treats
assembly, punch, and facet selection as intentions in one queue;
occurrence latch only ever fires on the boundary press.

### 3.3 Coordinator sensitivity, low-compute options

The coordinator is sensitive because it is where simultaneity,
atomicity, and crash windows meet. Design points:

- **Ordering**: single-writer sequencer; intentions from buttons,
  timer offer, USB anchor, model report, sync. Bounded queue
  (countable on one hand); no preemption inside a batch. Ordering
  rule stated: occurrence tick order, ties broken by queue arrival,
  both recorded.
- **Atomic pairs**: switch/lap/end+begin as one intention, framed
  batch, torn-write detectable, recovery to last good record saying
  so. Partial pair visible and recoverable, never silent success
  (GS2-006).
- **Occurrence vs commit**: latch tick at stable press edge;
  commit tick in envelope; delta is evidence. Assembly selection
  time never contaminates occurrence.
- **Crash windows**: (i) before latch — nothing happened, honest;
  (ii) latch to batch write — occurrence held in coordinator cache,
  the one true vulnerability; mitigate by writing a minimal
  boundary stub first (tick, class, run identity) before any facet
  work, facets after; (iii) mid-batch — framing + recovery;
  (iv) after write, before display confirm — duplicate-press guard
  via idempotent-retry law (§7.2, refusal 611 unflagged).
- **Low-compute options**: (a) loop + bounded ring queue, no heap,
  fixed-size intention records — smallest, recommended floor;
  (b) interrupt-latch + deferred queue — occurrence precision best,
  complexity in ISR discipline; (c) write-ahead stub journal —
  crash window (ii) closed hardest, flash wear cost. Options compose:
  (a)+(b) now, (c) if flash budget allows.

Weak spots first: single writer is a single point of failure by
design — if the coordinator wedges, nothing punches; watchdog and
stub-first writing are mitigations, not cures. Projected assemblies
may become a spam vector under model grants; class-scoped grants
(D-20) and uses/expiry bounds are the fence. Pending-tray window
length is a UX/law boundary: facets asserted long after punch are
reflect corrections, and the precedence rule (D-18) must say where
tray ends and correction begins.

---

## 4. REST vs BREAK selection; interruption family taxonomy

Correction incorporated: selecting REST shows **regular REST or
BREAK** as the choice at punch. Taxonomy proposal, for reaction:

**Interruption family** (spans that interrupt or suspend a primary
activity, distinguished by cause and return-intent):
- PAUSE — spontaneous deviation, return ASAP, cause facet.
- WAIT — held by external thing, return when released, blocked-on facet.
- REST — bodily limitation, recharge, span optional.
- BREAK — REST sanctioned with provided span, authority facet.

Consequences for D-19: none forced. PAUSE and REST remain primaries;
BREAK remains subvariant now selected explicitly at punch (better:
sanction claimed at punch, not inferred from span presence — a
stated-span REST for personal timing is not thereby a sanctioned
break, which resolves the earlier "stuck" worry). WAIT remains
profile-promotable; evidence here (pending-situation cousin, Erlang
queue) supports promotion in industrial/space profiles, not
universal primary. Flagged for Morgen: if BREAK selection at punch
feels primary-like in the hand, interface synonymy (D-23 option 2
revived as profile vocabulary) is available without record change.
No revisit of D-19 recommended on current evidence; the family
framing is a View/method grouping over primaries, not a seventh
primary.

---

## 5. Proposed GS2 register rows; decision questions

Rows (continue GS2-021..027 from probe):
- GS2-028 AMB: interruption has no kernel concept; suspension/phase/
  pending/gap coverage stated as profile mapping guidance.
- GS2-029 EXT: projected assembly + enacted citation as pre-staged
  entry mechanism; expiry/disposition of abandoned assemblies.
- GS2-030 EXT: coordinator contract — single-writer sequencer,
  occurrence latch, atomic batch framing, stub-first crash rule —
  as profile/device-port law candidate.
- GS2-031 AMB: PAUSE encoding end+begin vs SUSPEND/RESUME instance
  semantics; discriminating probe owed.
- GS2-032 AMB: BREAK sanction claim at punch (provided-by authority)
  vs span-presence inference.

Decision-shaped questions, dependency order:
1. Assembly shape: punch-immediately floor only, projected assembly
   allowed, or assembly required where prepared? (Gates coordinator.)
2. PAUSE encoding: instance ends and successor born, or instance
   suspends and resumes? (Gates resume citation and measures.)
3. BREAK selection: explicit at REST punch (regular vs break), span
   by grid after — confirm? (Gates gesture/UI.)
4. Pending-tray window: how long after punch do facet selections
   count as tray vs reflect correction? (Gates precedence rule.)
5. Coordinator crash rule: stub-first write always, or batch-only
   with stated window? (Gates flash/record format interaction.)

Nothing here decides. D-18..D-23 stand as staged; this investigation
feeds the recording batch and the next probe.
