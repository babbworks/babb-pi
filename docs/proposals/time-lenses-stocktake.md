# Time lenses stocktake — for the Babb foundation

Date: 2026-12-28 (evening). Status: **proposal / stocktake, not adopted design.**
Written at Morgen's direction: starting with the Bundy clock — duration as a
foundational aspect of time — revisit the project documentation and earlier
lenses, nearly all of which dealt with time, and sort what is essential to the
foundation from what should be parked.

The foundation Morgen said he likes (proposal, not adopted): Babb as a
person-bound log that creates its own world, patterned on how STREAM creates
itself — laws first, a genesis mark, then the log folds into register,
authority, and books; acts create things, grants, and kinds; Views are folds
over the log; devices are ports; a model is borrowed when available; scarcity
is the personality. Proposed build order: (1) genesis + log + fold kernel,
(2) clock as first View, (3) device port (T-QT Pro first), (4) reconcile
between Babbs, (5) character and model last.

Standing labels used below: **adopted** (owner decision on record),
**owner-confirmed** (owner said/observed it), **proposal** (written down,
awaiting owner), **exploration** (lab or meditation, proves only what it
states). Nothing in this stocktake adopts anything.

Terms, defined once:

- **Duration** — how long something lasted, measured between two boundary
  marks. It is not a timestamp.
- **Occurrence time** — when a boundary actually happened, on a stated clock.
- **Authority time** — the clock that decides whether a grant or validity
  window is in force. In STREAM only explicit anchors move it.
- **Anchor** — a recorded act that ties a device's counting clock to a wall
  clock, with source and uncertainty named.
- **Evaluation instant** — the "as of when" moment used to age a still-open
  interval. It is chosen by the reader, not recorded by the device.
- **Report window** — the slice of time a total is clipped to (today, this
  week). Also chosen by the reader.
- **Open span** — a begin with no matching end in the log so far. It is a
  statement about the log, not proof anyone is still working.
- **Fold** — replaying the log to compute the present state. A View is a fold
  with a declared method.
- **Stratum** — how strongly an act claims to be real: enacted (it happened
  under authority), reported (someone says it happened), projected (planned).

---

## 1. Inventory — every time lens we have

| Lens / concept | Source | Standing | What it says about time |
| --- | --- | --- | --- |
| Bundy interval reconstruction (`interval-union`) | `spec/lenses/bundy/draft.md` (STREAM repo copy) | proposal, draft for review | Duration is reconstructed from paired begin/end boundaries, half-open `[begin, end)`. Four distinct measures: run time (sum of runs), actor time (union per actor), wall coverage (union across actors), peak concurrency. Open spans reported separately, never folded into completed totals. Anomalies (duplicate begin, orphan end, negative duration, incomparable clocks) are reported with source addresses, excluded from totals, never silently repaired. |
| Bundy vision | `docs/lenses/bundy/vision.md` | exploration (white paper) | "Time has several honest answers." Two overlapping minutes can be 2 run-minutes, 90 wall-seconds, or 90 actor-seconds depending on the question; none is the one true amount of work. A view must show its basis and where its evidence stops. Open ≠ still working; liveness needs heartbeat evidence of its own. |
| Bundy technical overview + lab | `docs/lenses/bundy/technical-overview.md`; lab `2026-12-01-bundy-interval-reconstruction-codex` | exploration, with measured lab results | Three coordinates must not be conflated: replay cutoff (which log positions are visible), report window (what slice is measured), evaluation instant (when open spans are aged). A fourth, occurrence time, must be exposed separately from authority time — the lab proved the cost of conflating them: 15 of 25 assertions failed against a Reader that exposed only the anchor clock. Every begin must land in exactly one disposition: interval, open span, or excluded, with counts. |
| Board (open punches) | lens register `spec/lenses/README.md` | proposal | What is open *now*, as of an explicit evaluation time, with heartbeat age. The "now" view. Liveness is its own evidence, not an inference from an old begin. |
| Sessions | lens register | proposal | Activity grouped by splitting at a configurable gap. Inferred sessions must stay distinguishable from explicitly recorded spans — a guess about grouping is not a recorded fact. |
| Burroughs (ordered event listing) | lens register | proposal | Raw accumulation in order, with source addresses. Time here is sequence: journal order versus occurrence order are different claims and must be declared. |
| Hollerith (time-by-object matrix) | lens register | proposal | Events binned into a grid of time × object, each cell keeping its event references. Time as a declared binning; the bin width is part of the method. |
| Felt (event-count heat map) | lens register | proposal | Prefer quantity per unit time. A count, its first difference, and a measured rate are three different methods and must not be relabelled as each other. |
| Dey (behavioural signal) | lens register | exploration | Sampled signal with cadence and gaps: intensity, stability, fragmentation of activity over time. Each needs an exact definition and evidence basis; entropy features exist in the Operations lineage. |
| Cooper (polar projection) | lens register | exploration | Intensity projected by local time of day in a declared timezone. Repeated local hours (clock changes) and unknown timezone must be handled explicitly. The shape of a day, drawn round. |
| Erlang (queue) | lens register | proposal | Waiting time versus working time: queue occupancy, arrival and departure matching, open waits. Duration split into "waiting to start" and "being worked on." |
| Gantt (plan vs outcome) | lens register | proposal | Commitments and schedules against what actually happened; needs plan versions and evidence linking actual work to a plan. Time as intention compared with time as record. |
| Shewhart (process variation) | lens register | proposal | Variation against a declared baseline and control limits. Time as a series judged against its own history. |
| Regeneration (longitudinal adaptive state) | lens register | exploration | Long-term adaptive state that changes with accumulated history. Constructs still need qualification before use. |
| Frick (state transitions) | lens register | proposal | Before/after state pairs and transition history. Time as the order in which a thing changed state. |
| Pacioli (signed quantities) | lens register | proposal, with implementation evidence | Running balances per book, account, and unit. Not a time lens itself, but the accounting shape duration could borrow: quantities that must sum to zero across legs. |
| Baldwin / Grant (deltas, derived metrics) | lens register | proposal | Version comparison and derived series (counts, second differences) over a declared grid. Time as the axis along which change is differenced. |
| Babb first device: genesis + Bundy Clock | `docs/proposals/babb-bundy-first-device.md` | proposal; preview owner-confirmed working (OBS-001) | One session, classified intervals WORK / RELATED / BREAK, PAUSED counts none. Work total = WORK + RELATED, related separately identifiable. Open interval age separate from completed totals. Never invent duration while unpowered. Gesture commit point versus recorded occurrence time still needs design. Session finish/fresh-start and power-loss recovery undecided. |
| Five pillars | `docs/pillars.md` | owner-confirmed 2026-11-22 | Presence/continuity is the soul: "you can always reach me, and I always remember where we were." Memory and uptime before intelligence. Many Babbs reconcile when they next touch — divergence in time is normal, merge is an event. The log accretes over years into a ship's log; history is the product. |
| Concept v2 / hourglass waist | `docs/concept-v2.md` | proposal (archive) | Lenses are pure projections, rendered never stored — timesheet beside task list, journal, balance. "Compute when you can, answer when you must": expensive engines pre-bake nuggets into the log when plugged in; thin channels select them later. Babb *time-shifts* intelligence across the day. Capture → reflect → nudge as the daily loop. |
| Daily shape / interaction loop | `docs/open-questions.md` Q1b, Q2 | open question | When does Babb appear — morning move, end-of-day move? What are the loop's wall-clock anchors? Capture→reflect→nudge versus record→recall→recommend undecided. |
| Whitepaper | `docs/whitepaper/…-v1.md` | exploration | Time primitive stated plainly: "how long things took, when they began, what fell in which window." Thin windows in a day (an hour of 2G, a scheduled comms budget, light-time delay) as the normal condition Babb serves. End-of-day spoken summary: "today: 7h, 2 jobs done." |
| STREAM anchor discipline | memory: stream decisions, cards 1–16, d-038 | adopted (STREAM) | Only explicit anchors move the authority clock; the anchor grant is delegable, root by default, scoped and revocable. Entries relying on a withdrawn anchor are marked unsupported by the Reader, not rewritten. A wall clock is not authoritative by itself. |
| STREAM horizon / pace / purpose | memory: stream constitution Q1–Q34 | adopted (STREAM) | Every initiation carries a horizon (how far ahead it reaches) and reason in the kernel; purpose and pace are annotation that can be promoted. Systems spawn at different paces. Time is declared at birth, not discovered later. |
| STREAM suspension vs closure vs exhaustion | memory: stream decisions | adopted (STREAM) | Suspended is alive and resumable, in two declared modes (suspend-while-consuming-horizon, suspend-while-holding); closed is complete; exhausted is spent. No resurrection of the closed. A pause is not a closure, and neither is a death. |
| STREAM phases | first-device proposal §GEN Spec 2 mapping | adopted (STREAM), mapping to Babb unverified | Begin, end, sample, instant are distinct phases. An end requires a live matching begin. A sample observes without posting effect — looking at the clock must not change the record. |
| STREAM strata | memory: stream constitution | adopted (STREAM) | Enacted, reported, projected are different strengths of claim; promotion only by an enacted act. A planned interval, a reported interval, and a punched interval are not the same evidence. The reported-interval probe found record-only begins did not pair with ends in the reference kernel — a real gap, patched only experimentally. |
| STREAM seals / prefix | memory: d-093, Bundy overview | adopted (STREAM) | Seals are irreversible; correction is by later act. A fixed log prefix makes a historical answer stable forever; a moving evaluation instant changes open ages without changing history. Reproducibility means naming the prefix. |
| STREAM expiry / freshness | memory: stream decisions | partly adopted, parameters open | Validity windows, grant expiry, and profile freshness fail closed. How long evidence stays fresh is a declared profile choice, not a default. |
| Time tiers T0–T3 + USB anchors | registers IDEA-002; 2026-12-28 time rehearsal | proposal | T0 monotonic counting only; T1 wall estimate with source and uncertainty; T2 persistent real-time clock across power loss; T3 disciplined network/GNSS time. Durations always from monotonic ticks; anchors only translate ticks to estimated wall time. Sleep is a time state with its own quality flag; dead battery means the gap is unknown, never invented. |
| Workwarrior / TimeWarrior practice | `routines/definitions/workwarrior-logging.md`; daily use | owner-confirmed practice | Task start/stop drives the time interval; journal entry before marking done; one profile, named journals per area. The lived discipline: time tracking is attached to named work, and the record of what was done is written while fresh, not reconstructed at week end. |
| heybabb seed | decisions D-09; concept v2 | owner-confirmed direction | The already-living Babb seed: compiled JSON, optional model, character layer in `babb-state`. Proof a Babb can exist before the waist is finished — continuity first, intelligence borrowed. |
| Pulse Loop | memory 2026-12-05/06 | exploration (meditation model) | Eight-node ring, circulating pulses, one watcher whose log is the only record; delay and bits-in-flight from wire physics. Stop wipes the log; restart has no memory. A meditation on presence, heartbeat, and what a record is when nothing is stored — explicitly not the standard. |
| Recording registers (OBS/DEV/REL/FND/IDEA/EXP) | `registers/` installed 2026-12-28 | owner-confirmed install | Evidence itself is time-stamped and claim-labelled; device registry will carry genesis date and anchor history per device. The project's own memory follows the same law as the product: append-only, dated, unknowns marked unknown. |

---

## 2. Essential aspects for the foundation

Each item: the mechanism, why it is essential, and where it lands in the
proposed build order (1 kernel, 2 clock View, 3 device port, 4 reconcile,
5 character/model).

**E1. Duration is two boundary acts, paired by identity.**
Mechanism: an interval exists because a begin act and an end act cite the same
scoped run identity; the interval is half-open `[begin, end)`, so back-to-back
intervals neither overlap nor gap. Why essential: this is the Bundy lesson and
the STREAM phase lesson agreeing — duration is not a number someone typed, it
is a relation between two recorded marks. Everything else (totals, sessions,
days) is arithmetic over these pairs. Lands in: step 1 (phase and pairing in
the kernel), exercised first in step 2.

**E2. Four time coordinates, never conflated.**
Mechanism: occurrence time (when it happened), authority time (what grants
believe), evaluation instant (as-of when we age open spans), report window
(what slice we total). Each answer names which coordinates it used. Why
essential: the Bundy lab's 15-of-25 failure was exactly this conflation, and
the device rehearsal reached the same split from physics (monotonic ticks
versus wall estimates). One "timestamp" field cannot carry four meanings.
Lands in: step 1 (record shape), step 2 (clock View declares its basis).

**E3. Monotonic counting underneath, anchors on top, uncertainty stated.**
Mechanism: durations computed only from a forward-only tick count with boot
identity; wall time enters only through anchor acts naming source and
uncertainty; sleep and power loss are recorded as quality states, and an
unobserved gap stays unknown. Why essential: a pocket device will sleep, drift,
and die; honesty about which seconds were actually counted is what makes the
totals worth trusting — and it matches STREAM's adopted rule that only anchors
move authority time. Lands in: step 1 (anchor act), step 3 (device tick, sleep,
battery), tiers T0/T1 first.

**E4. Open is a statement about the log, not about the world.**
Mechanism: an open span shows its begin and its age at a stated evaluation
instant, in a separate column from completed totals; claiming "still working"
requires heartbeat evidence (Board lens), with heartbeat age shown. Why
essential: presence is pillar 1, and false presence is worse than admitted
absence. This one distinction keeps the home screen honest. Lands in: step 2
(clock View), step 3 (heartbeat while awake), step 4 (freshness across Babbs).

**E5. Every begin gets a disposition; anomalies are shown, not repaired.**
Mechanism: each begin lands in exactly one of interval / open span / excluded,
with counts; duplicate begins, orphan ends, kind mismatches, and incomparable
clocks are listed with source addresses. Why essential: a personal log will
contain mistakes, double-presses, and crashes; a foundation that silently
drops or invents evidence cannot be the keeper of a working life (pillar 4).
Lands in: step 1 (refusal and anomaly shapes), step 2 (View accounting).

**E6. Several honest measures, each named.**
Mechanism: run time, actor time, wall coverage, and peak concurrency computed
and labelled separately; on one device the live case is WORK, RELATED, BREAK,
and work = WORK + RELATED with related still identifiable. Why essential: the
moment two intervals overlap — related work during work, two Babbs, an agent
alongside — a single "time worked" number becomes a lie by omission. Naming
the measure is cheap now and impossible to retrofit honestly. Lands in: step 2.

**E7. Classification is declared, not built in.**
Mechanism: WORK / RELATED / BREAK are declared kinds or facet values in the
log's own declarations, with the relation "related counts toward work" stated
in the View's method, not hard-coded as kernel truth. Why essential: kinds must
be declared or acts refuse (STREAM KIND-01/02, adopted); a person's categories
will change over years, and the log must still read old intervals correctly.
Lands in: step 1 (declaration at genesis), step 2 (method definition).

**E8. Session is explicit grouping; pause, suspension, closure are different.**
Mechanism: intervals carry a session identity by declaration; inferred
grouping (Sessions lens gap-splitting) is a View suggestion, never written back
as fact. Pausing the clock, suspending a board, closing a session, and
exhausting a grant are four distinct states with distinct resume rules. Why
essential: "how much today?" (FND-007) needs sessions and days; conflating pause
with suspension or closure is how resurrected and double-counted work happens.
Lands in: step 1 (lifecycle states), step 2 (session/day totals).

**E9. Horizon and pace are declared at birth.**
Mechanism: genesis and each initiation state horizon and reason; purpose and
pace ride as annotation that can be promoted. Why essential: this is STREAM's
purpose layer, and it is what turns a duration log into a companion — Babb
knows whether an interval serves a day, a season, or a generational purpose,
and at what pace it expected to move. Without it, totals are arithmetic;
with it, reflection has something to reflect against. Lands in: step 1
(genesis fields), step 5 (reflection uses it).

**E10. Strata: punched, reported, and planned time are different evidence.**
Mechanism: enacted intervals (punched live), reported intervals (entered after
the fact), and projected intervals (planned) carry different strata; promotion
only by an enacted act. Why essential: real life includes forgetting to punch;
the honest fix is a labelled reported interval, not a backdated fake punch.
The reported-pairing gap found in the probe must be closed deliberately, not
papered over. Lands in: step 1 (stratum in record), step 2 (View separates
strata in totals).

**E11. Corrections append; seals and prefixes make answers reproducible.**
Mechanism: a mistaken punch is corrected by a later act citing it; a View
answer names its log prefix, method version, window, and evaluation instant,
so the same question tomorrow gives the same historical answer. Why essential:
pillar 4 (history is the product) and pillar 5 (brain you can open) both
require that Babb can show its working. Lands in: step 1, used by every View.

**E12. The daily beat is a time structure, not a notification setting.**
Mechanism: capture during the day, reflect at a declared anchor (evening,
USB sync, charge), nudge at a declared anchor (morning); expensive thinking
pre-baked into the log when power and model are available, selected later on
thin channels. Why essential: concept v2's time-shifting is how a scarce
device stays intelligent; the whitepaper's end-of-day summary is the felt
product. The loop's exact anchors are still an open question (Q1b/Q2), but
that there *is* a beat belongs in the foundation. Lands in: step 4 (sync as
ritual), step 5 (voice of the beat).

**E13. Freshness and expiry fail closed.**
Mechanism: grants, anchors, and presence claims carry validity; when evidence
is stale, Babb says so and narrows what it will assert, rather than coasting.
Why essential: scarcity as personality (pillar 2) is partly this — Babb would
rather say "last seen Tuesday" than pretend. Lands in: step 1 (validity),
step 4 (reconcile freshness).

---

## 3. Hybrid concepts worth forming

**H1. Pocket Board** — parents: Bundy + Board.
Mechanism: the home screen is a Board View over the same log the clock writes:
what is open, since when, heartbeat age, and today's completed totals, each
labelled. One fold, two questions ("what's running?" and "how long so far?").
Risk: implying liveness the evidence does not support; mitigated by E4
discipline (age and heartbeat shown, stale stated plainly).

**H2. Declared session, suggested session** — parents: Bundy + Sessions.
Mechanism: sessions are explicit identities in the log; separately, a Sessions
View may *propose* groupings by gap ("these five intervals look like one
morning's work — name it?"), and only the owner's confirmation writes the
grouping as fact. Risk: suggestion fatigue; keep proposals to the reflect beat
(E12), never mid-interval.

**H3. Day-shape** — parents: Cooper + Bundy + daily beat.
Mechanism: intervals projected by local time of day over weeks, drawn as a
round day (polar) or a simple strip on the small screen: when work, related,
and break actually happen, against the declared morning/evening anchors.
Risk: timezone and clock-change handling (Cooper's known trap); needs anchor
quality (E3) before it means anything. Form after T1 anchors are routine.

**H4. Pace against horizon** — parents: Gantt + STREAM horizon/pace + Bundy.
Mechanism: a purpose declares horizon and expected pace at initiation; Bundy
totals fold actual duration against it; the reflect beat can say "third week
of a six-week horizon, pace is half of declared" — as arithmetic with basis
shown, not judgement. Risk: turning Babb into a productivity scold; the
measure must stay descriptive and owner-tunable (pillar 5), or not ship.

**H5. Waiting versus working** — parents: Erlang + Bundy.
Mechanism: a task can be in queue (declared, waiting) before its first begin;
duration splits into waiting-to-start and being-worked, with open waits aged
like open spans. For one person this is the honest shape of a backlog.
Risk: queue discipline theatre — recording waits nobody will read. Worth
forming only when tasks (not just clock) are live in the log.

**H6. Fragmentation, gently** — parents: Dey/Felt + Bundy.
Mechanism: rate and fragmentation of intervals (many short punches versus few
long ones) as a reflect-beat observation with exact definition, e.g. median
interval length and switches per work-hour. Risk: behavioural-signal creep
into surveillance of oneself; definitions must be exact, local, and deletable
by striking the View, never the evidence.

**H7. Anchor ritual** — parents: time tiers + daily beat + reconcile.
Mechanism: plugging in USB (charge/sync) is the declared moment Babb takes a
wall anchor, exports, verifies its fold against the host Babb, and speaks the
day summary. One physical ritual carries time discipline, reconciliation, and
reflection. Risk: ritual dependence — if sync is rare, anchors go stale; E13
freshness must degrade gracefully between rituals.

**H8. Pulse as heartbeat** — parents: Pulse Loop + Board.
Mechanism: while awake and running an interval, the device emits a sparse,
recorded heartbeat (sample phase, no posting effect); Board freshness is then
evidence, and a dead battery leaves a last-pulse time instead of a mystery.
The Pulse Loop meditation contributes the felt idea — presence as a circulating
signal with one watcher holding the record — without importing its physics.
Risk: storage and power cost of heartbeats on a small device; cadence is a
measured budget decision (FND-005 capacity), not a default.

**H9. Time as a book** — parents: Pacioli + Bundy.
Mechanism: duration treated with accounting discipline: every interval posts
to exactly one classification book; books fold from legs; a day's books must
account for counted time plus declared uncounted gaps, so missing time is a
visible balance, not an absence. Risk: forcing non-financial boards into
categories STREAM explicitly does not force; keep opt-in per profile.

---

## 4. Park list — with reason and revisit trigger

| Parked | Reason | Revisit when |
| --- | --- | --- |
| Multi-actor measures as product features (peak concurrency, cross-actor wall coverage) | One person, one device first; the measures are defined (E6) but nobody needs the dashboard yet. | A second Babb or an agent punches into the same log (step 4 reconcile). |
| Hollerith matrix, Baldwin/Grant differencing | Analysis views for large histories; no history exists yet to analyse. | Months of real intervals exist and a question needs the grid. |
| Shewhart control limits | Needs a baseline and a reason to judge variation; premature judgement is the H4 risk without the benefit. | Owner asks "is this week unusual?" against real data. |
| Regeneration adaptive state | Constructs unqualified in its own register; would import undefined behaviour into the foundation. | Its research qualifies constructs with tests. |
| Dey entropy / behavioural scoring | Surveillance-shaped; exact definitions exist in lineage but no owner need stated. | Owner asks for fragmentation (H6) in those terms. |
| Cooper geometry beyond day-shape strip | Polar projection is a rendering choice; the underlying local-time question is H3. | A larger screen View is being designed. |
| Erlang at factory/fleet scale | Queueing for machines is STREAM-irl territory, not the pocket foundation. | Industrial pilot, separately. |
| Whitepaper space/thin-window scenarios as requirements | They motivate scarcity but must not become spec; the device in hand is the requirement. | A real thin-channel deployment is chosen. |
| Character/voice design (heybabb voice spec) | Step 5 by design; continuity must survive voice absence. Reference kept, not adopted. | Kernel + clock + port are stable and lived with. |
| Record format (binary vs JSON on device) | Already deferred by owner (IDEA-001, issue #10); this stocktake does not reopen it. | Owner returns to the card. |
| STREAM conformance claim for the device | Probes are evidence, not conformance; reported-interval and occurrence-time gaps are open. | A pinned spec revision, fixtures, and independent replay exist. |
| Pulse Loop physics (wire delay, bits in flight) | Meditation, explicitly not the standard; its gift to Babb is H8's heartbeat idea only. | Never as mechanism; keep as meditation. |
| Capture→reflect→nudge naming (vs record→recall→recommend) | Wording choice inside an open question; the beat itself is E12 regardless of name. | Daily shape decision (Q1b/Q2) is taken. |

---

## 5. Open questions for Morgen (decision-shaped, max five)

1. **Session and day:** is a session something you explicitly start and finish
   (a declared grouping), with "today" derived from anchors — or should the
   day itself be the session, opened by the first punch and closed at the
   evening beat? This decides E8's shape and FND-007's fix.
2. **Reported time:** when you forget to punch, may Babb record a reported
   interval after the fact (labelled, separate in totals), or is unpunched
   time simply uncounted forever? This decides whether E10 is a feature or a
   refusal.
3. **Heartbeat:** should the device record a sparse pulse while an interval
   runs, so "still working" and "last seen" are evidence — accepting the
   storage/power cost — or is open-span honesty (E4) enough without liveness?
4. **Pace:** do you want Babb to compare actual duration against declared
   horizon/pace at the reflect beat (H4), descriptively and tunable — or is
   any pace comparison out of character for Babb, however gently done?
5. **The beat's anchors:** morning nudge and evening reflect tied to wall
   clock, to the USB/charge ritual (H7), or to first/last punch of the day?
   This decides what the daily shape (Q1b) is anchored to when wall time is
   uncertain.

---

*Sources read for this stocktake: Babb docs (concept v2, pillars, journey,
decisions, open questions, first-device proposal, whitepaper), registers
(OBS/DEV/REL/FND/IDEA/EXP), Bundy draft/vision/technical overview, STREAM lens
register, Bundy lab README, STREAM memory topic files (constitution,
decisions), Workwarrior logging definition, and memory search for Pulse Loop /
heybabb / anchor discipline. Standing labels are as recorded in those sources;
where a source is a local copy, the repo remains canonical.*
