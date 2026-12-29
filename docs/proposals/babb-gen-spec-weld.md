# Babb × STREAM gen-spec-2 — the weld

Date: 2026-12-29. Status: **proposal / foundation exploration, not adopted
design, not a conformance claim.** Morgen's direction: "take stream gen spec 2
in its entirety and attempt to weld this together with the needs we've
identified for a Babb to be properly created."

Companions: AUDIT.md, DESIGN-REFLECTION.md, TIME-LENSES-STOCKTAKE.md,
MASTER-LENS-EXPLORATION.md, KERNEL-PRIMITIVES-REHEARSAL.md.

Standing labels: **adopted law** (gen-spec-2 as adopted/amended),
**owner-confirmed** (Morgen said/observed it), **proposal** (written down,
awaiting owner), **exploration** (lab/meditation, proves only what it states).

## Which spec text was welded

Read in full: `bulk-holes-fix/spec/versions/gen-spec-2.md`, 1,750 lines —
adopted 2026-12-18, amended in place: secondary-reachable (§2.8, SEC-01),
holes bundle (boundary pin PIN-01, born-empty EMPTY-01, canonical reorder
CANON-01), tagged digest (§8.4, DIGEST-01, 2026-12-19), Cards 2–12 recorded
as bridge/service-layer bindings (§15). Two later adopted amendment families
are **not fully in that text** and are welded from the memory record
(`~/memory/topics/stream.md`), labelled where used: case-folding (d-131 /
CASE-01, PR #216 — fold before canonicalisation/digest, closed lowercase
ASCII grammar, refuse 711 outside it) and kind declaration (KIND-01/02 —
undeclared kinds refuse 712, grant `scope.kind` must name a declared kind,
kernel built-ins auto-declared in genesis, service kinds opt-in by board
template plain/work/factory). Where the pack copy and versions copy of the
spec are known to lag each other (first-device proposal, research snapshot
1a6c2d1), this weld follows the text named above and flags the seam rather
than silently combining revisions.

Terms, defined once. **Board**: a STREAM action-system with its own log
context, centre, grants, and books; boards spawn child boards. **Act**: one
recorded move at a coordinate in the 128, with phase, roles, stratum.
**Fold**: replaying the log to derive present state; the Reader's fold, not
author intent, is legality. **Grant**: scoped, revocable authority; absence
is never a wildcard. **Stratum**: enacted / reported / projected — fact,
report of fact, plan. **Anchor**: explicit act tying board time to a stated
clock; only anchors move authority time. **Profile**: named, hash-identified
extra rules layered on the base kernel for a kind of board. **Lens/View**:
derived, disposable, labelled projection over the log.

---

## 1. The weld principle

Babb is not a second standard beside STREAM, and STREAM is not a library
Babb calls. The weld is: **a Babb is a person-bound STREAM world** — one
genesis, one root board, child boards for concerns — **run under a Babb
profile, through device ports, with lenses as its face.** Four layers, each
with a different standing, never blurred:

### 1.1 Inherited unchanged — adopted law

Everything in gen-spec-2 §§0–17 and Appendix B is inherited as law, not
adapted by taste: two-layer constitution, 128/monoid computable addresses,
clause precedence and refusal codes, fail-closed authority, strata, typed
absence, conservation and kernel-baked accounting, anchors-only time,
canonical form and seals, profiles, Reader labelling, migration by declared
break, conformance gate. If Babb behaviour would refuse under gen-spec-2, it
refuses in Babb, or the divergence is a declared break with a name — there
is no third option. This corrects the kernel-primitives rehearsal where it
diverged: Pacioli's core (conservation, books as folds of legs, book birth)
is kernel law (§8), not a lens; only its presentation is a lens. The 128 and
monoid are half the constitution, not decoration (§§1–2).

### 1.2 Babb profile / application — proposal, inside the law

What Babb adds *within* gen-spec-2's own extension points: a **Babb profile**
(§11) declaring parameters (freshness, consent numerics, pace bounds,
capacity bounds), promoted fields if any (§11.6, with bridge + declared loss
+ vectors + cost), kind trees for the four primitives (tasks, notes, time,
resources — owner-confirmed spine, D-03), bridge records (§1.4) compiling
Babb purpose kinds (punch, pause, capture, nudge…) to coordinates, and
device-class profiles narrower than the Babb profile (§11.4). The five
pillars (owner-confirmed) map onto profile and Reader, not kernel: continuity
= log-is-memory + reconcile; scarcity = channel budgets and Reader
projection discipline; many Babbs = boards + contact (§11.7); keeper of
working life = kinds + lenses accreting; open brain = profile document and
`.babbrc`-style packs as authored, hash-pinned, inspectable rules.

### 1.3 Proposed extensions back to STREAM — proposal, labelled

What Babb needs that gen-spec-2 does not legislate (device time, pocket
power, gesture occurrence, flash capacity, physical possession — §4 below).
Each is proposed first as Babb-profile discipline; any that proves general
is offered back to STREAM as a declared amendment with vectors, never
smuggled in as if already law. The prototype's reference-JSON journal is
exploration evidence for these, not a wire format.

### 1.4 Conflicts and tensions, resolved or parked

- **Scarcity vs explicitness.** Gen-spec-2 demands explicit fields, no
  defaults, omission refuses (§3.2, §11.5); Babb's soul is a two-button
  pocket device. Resolution: explicitness lives in the opening/profile
  template, preconfigured and reviewable; the person confirms only choices
  they must meaningfully make (first-device proposal). The log stays
  explicit; the gesture stays scarce. No kernel relaxation.
- **Continuity vs no resurrection.** Babb must "always remember where we
  were"; §4.1 forbids resurrecting closed/exhausted boards. Resolution:
  Babb's root board is generational-horizon and does not close in ordinary
  life; device loss is suspension/interruption, not closure; a successor
  Babb is a new initiation citing the parent, genealogy declared — which is
  continuity with honest parentage, not resurrection.
- **Many Babbs vs one writer per board.** §12.1: one writer per board,
  serialised before the kernel. Many devices therefore means many boards
  (child boards per device/concern) plus contact/reconcile, never two
  writers racing one board. Parked: exact board granularity per device.
- **Borrowed model vs authority.** A model is a principal under grant
  (§5.7 owner-under-grants applies a fortiori); its acts are enacted only
  within grant, its observations reported, its plans projected. Continuity
  without a model is then automatic: kernel + clock + lenses never depended
  on it. Tension: grant uses/expiry for an always-on assistant — profile
  parameters, fail-closed (§5.5).
- **Duration-first vs anchors-only time.** §9 legislates authority time;
  Babb's foundation is witnessed duration. Resolution: duration is phase
  pairing over monotonic evidence carried in acts (extension, §4.1);
  anchors govern expiry/horizon/day-boundary only. Neither clock impersonates
  the other — the stocktake's four coordinates (occurrence, authority,
  evaluation, window) kept distinct.
- **Prototype reality vs law.** The flashed preview (owner-confirmed
  working, OBS-001) uses broad grants, a saved-state blob, LOG ERROR —
  each a named audit finding (FND-003/004/008). The weld treats the preview
  as exploration to migrate from (§15 discipline), never as precedent.
- **Centre evidence.** Purpose/pace promotion (§11.6) and the centre gate
  (§3.2) remain open in STREAM itself; Babb must not claim pace legality
  until discriminating probes exist. Parked with the standard.

---

## 2. Section-by-section weld

### §0 Derivation front matter
The five stipulations are Babb's birth conditions. Reader: the fold on
device or host decides legality — Babb's character never overrules a refusal.
Four operations: the unfolding the genesis animation may *show* but must not
claim to prove. Root trust: Human confirmation on device is root trust
supplied outside the kernel — explicitly not authentication of a named
person (first-device proposal). Measure: durations and resources are typed
measures, wrong-by-an-amount is sayable. Time: order + horizons; wall time
only via anchors. Babb inherits the honesty grades: stipulated is stipulated.

### §1 Constitution, bridge, clause precedence
Discipline layer = the waist (concept-v2's hourglass middle, now concrete).
Purpose layer = Babb's reason to exist: initiation of a person's action
systems, horizons from instant (a punch) to generational (the root Babb).
Bridge (§1.4) is where Babb vocabulary is disciplined: every Babb purpose
kind — punch-begin, classify, capture-note, assign-task, spend — compiles to
coordinate + phase + roles + grant with declared loss, or refuses. Fixture
shorthand (WORK, BREAK as strings) never becomes invented kernel verbs.
Clause precedence (§1.6) is Babb's refusal grammar: the device shows *which*
clause refused, in scarce voice, instead of LOG ERROR (FND-004). Duplicate
law (clause 2) is the pocket retry rule: identical re-press with retry flag
is a no-op; unflagged identical refuses 611 — gesture design must mint
distinguishing identity per genuine repeat.

### §2 Geometry: the 128, phase, monoid, secondary
Phase is the Bundy escapement: begin/end pairs are intervals, sample is a
gauge reading posting nothing, instant is a point act. Strict phase in every
stratum (G1): an end without live begin refuses 603 even reported — the
clock cannot be repaired by reporting a closure that never began; that fact
is a NOTE sample instead. Addresses: monoid paths are Babb's family tree —
root ε = the person-bound Babb; child boards are words; computable, never
assigned; address confers no authority. Naming folds case-insensitively
(§2.4; strengthened by CASE-01: fold before digest, lowercase ASCII grammar,
711 outside) — Babb names are never case-sensitive, units excepted.
Secondary-reachable positions (§2.8) give Babb its "close the pending
situation" moves — expire a request, recall a delegation, release a reserve
— only by citing the live antecedent, single-use, same stratum. Babb v1
should implement none of §2.8 on device until vectors exist (§16.3); the
positions refuse 600 in existing kernels, which is safe, stated behaviour.

### §3 Initiation, boards, centre
**Boards = ?** The root board is the Babb: person-bound, generational
horizon, reason `serves` (the person's working life). Child boards are
concerns with their own horizon/pace: a work engagement, a project, a
device session board, a shared board with a bookkeeper's Babb. Spawning is
recursion with attenuated authority — a device board is carved from parent
positions and cannot widen. Centre fields: horizon and reason-relation are
kernel fields at every opening; purpose and pace are declared annotation,
digest-bound, never silently absent. Babb root opening states, explicitly
(§3.2 field list): owner principal + boundary, profile hash + parameters,
centre fields, book placement, kind roots with canonical units, initial
grants — no defaults. Genesis ritual (§3 below) is this field list made
human: template preconfigures, person confirms, log records.

### §4 Lifecycle
Open / suspended / closed / exhausted / severed, no resurrection. For Babb:
clock pause is **not** board suspension (first-device proposal) — pause is
absence of interval; suspension is a board state with declared mode
(`suspend-while-consuming` clock keeps running vs `suspend-while-holding`
horizon pauses, chosen at opening, unchangeable). A pocket device asleep is
neither: it is a port state (§4.2 extension), and conflating the three is
the exact error the weld forbids. Closure spectrum (offer / carry-out /
scoped force) maps to ending an engagement, archiving a concern, emergency
revocation of a lost device board — force only under scoped grant with typed
reason and Reader mark. Closure disposition (§4.4): every book and pending
item settled, transferred, or typed gap, atomically — Babb never silently
absorbs a balance, a reserve, or an open interval at closure.

### §5 Authority
Fail-closed matrix; authority only narrows; boundary pin + no syntactic join
(one named grant covers each act); born-empty bottom grant; in-rule C (both
boundary and member authority); auto-acceptance scoped and revocable,
self-consent never unbounded; consent mechanics kernel, numerics profile;
anchor authority grant-scoped; **owner under grants** — Morgen's own acts
cite grants like anyone's. For Babb concretely: human (root, anchor holder
by default), Babb-device principal (narrow grants: begin/end intervals of
declared kinds on its board, NOTE captures, sample heartbeats), borrowed
model principal (reported/projected by default, enacted only under explicit
scoped grant with uses/expiry), other Babbs (contact grants scoped to a
shared concern — the bookkeeper pairing). Physical possession is **not**
authority in the kernel (§4.5 extension): it is root-trust evidence at the
port, and the weld keeps that boundary bright. The prototype's `$open`-style
grants (FND-008) are precisely what §5 forbids hardening.

### §6 Strata and phase
Enacted = punched/witnessed. Reported = told to Babb (imported timesheet,
model observation, other device's claim) — crosses only by promotion: enacted
act, authority, adjust + reason, once. Projected = plan, target, forecast —
never promotes, never crosses; taking effect is a fresh enacted act citing
the projection. This is Babb's honesty engine: targets and nudges live in
projected stratum; the Bundy totals fold enacted intervals; reported time
is labelled and separable (stocktake E10). Whether Babb *accepts* reported
time at all is an owner decision (§5), but if it does, §6 is how.

### §7 Absence, causality, concurrency
Typed absence: unknown wall time, unknown gap, unobserved interval are
distinct typed gaps, incomparable, no catch-all — Babb never invents
unobserved time (owner-confirmed prototype behaviour, now law-shaped).
Causality by explicit citation: session grouping, correction targets,
promotion provenance are citations, not timestamps. Rival acts never
silently win — two devices claiming the same interval is rivalry shown by
the Reader, not last-writer-wins. Fragmentation intended: many Babbs
divergent is normal; order-independence only under stated criterion.

### §8 Quantities, books, placement
Conservation kernel; books keyed (boundary, kind), born at first committed
`to` leg, balance is fold, never stored truth — the prototype's second
saved-state blob (FND-003) dies here. Four primitives as kinds: time
(canonical unit declared — milliseconds of duration), tasks (unit: task,
axes as declared), notes (typed text/digest values, §8.4 — prose lives
outside, digest cited; scarcity pillar served), resources (money/units with
outside issuance grant-scoped, §8.5). Posting requires admitted boundary +
covering grant (F4) — a device cannot post into a concern it was never
admitted to. Category algebra (§8.8) opt-in: Babb's resource books may
declare axes and inherit A = L + E + I − X checked at seal; time/task books
stay uncategorized under conservation alone — accounting never forced as
costume. Placement declared in opening: root-level books vs device-board
books is a stated choice with closure consequences.

### §9 Time
Anchors-only authority clock; wall-clock never truth; reversed anchor marks
dependents unsupported, verdicts stand; freshness profile-declared,
fail-closed; board time clause 9, grant expiry clause 10 last. For Babb:
USB host time, phone time, NTP are anchor *sources* under anchor grant with
rate/max-jump/validity scope — a supplied date is not automatically a valid
anchor. Day boundary, horizon deadline, grant expiry read authority time;
duration reads monotonic evidence (§4.1 extension). Clock shrink is a named
probe family — Babb's drift measurement (§4.1) is that probe made product.

### §10 Canonical form, seals, equivalence
Canonical-or-refused; split history/effect digests; canonical reorder law
(CANON-01): history digest over canonical order of independent acts —
arrival order not digest-attested, log still records it. On ESP32 this is
the hard engineering: canonical bytes, sha256 chain, footprint/conflict
computation for reorder, snapshot carrying canonical prefix except across
seal barriers (§11.9). Weld position: device v1 seals frequently (seal =
barrier = bounded reorder window), exports canonical acts, host verifies;
device-side full canonical-order digest is a conformance-gated claim, not
assumed. Seals irreversible (d-093): pack binds and peer pins are seals —
pairing two Babbs pins, correction is a later pin. Refusal code table is
the device's error vocabulary, mapped to scarce human words by the Reader,
codes retained in the record.

### §11 Variant boards and profiles
The Babb profile lives here: content-hash identity declared in opening, no
mid-life change (upgrade = new initiation citing parent), one profile per
board, authored composition, child same-or-narrower, typed parameters
explicit at opening (no legality defaults), promotion only with bridge +
loss + vectors + cost, contact homomorphism-or-refuse with receiver
admission, governance open with vectors required. Device classes are
narrower child profiles: T-QT Pro profile (capacity bounds, freshness,
consent numerics, gesture parameters), phone profile, host profile — same
Babb, different resolutions, narrowing only. Variant boards need a
homomorphism to base 128 or they are forks refusing at contact — a device
that cannot speak the 128 is not a Babb, however charming. Snapshots are
caches, never authority; pruning only over sealed prefixes — the flash
capacity answer (§4.4) is built from this, not invented beside it.

### §12 Reader
Reader = Views/lenses: derived, disposable, labelled (stratum, approximant,
unsupported, auto-vs-manual, forced closure, declared loss, gaps, rivalry).
The master lens machine is a Reader composition: Burroughs tape → Frick
state → Bundy intervals → Sessions → Hollerith → Pacioli presentation →
Felt/Dey → Cooper dial → Board now → Gantt → Erlang → Shewhart → Baldwin/
Grant → Regeneration, each method+version declared, outputs carrying source
addresses. Genero outside kernel (§12.1) is Babb's engine/channel layer:
scheduler, notifier, adapters, transport, identity/auth, predicate
evaluation — one writer per board, compose through bridge, stratum honesty,
samples labelled, clock is an actor, predicates identified (GRADE/ATTEST).
Capture/project/reconcile (concept-v2 contract) = compose-act / Reader /
contact, with semantics richer than the sketch.

### §13 Transmission and claims
Wire claims need matched legality, population bounds and distribution stated
before numbers (§13.1); exceeding declared bounds refuses fail-closed.
For Babb: sync payloads between devices state boards/grants/books/depth/
acts bounds in the profile; two-byte addressing and codec compression
claims are experimental until a corpus supplies distributions. Scarcity
voice is a Reader budget, never a licence for unpriced byte claims.

### §14 Fuse determinations
Approved concepts at stated layers with settling tests: partial order,
parallel causes, contact-history derived, path dependence, genesis honesty,
differentiation, estimate discipline, authored thresholds (profile). Babb
inherits them as design constraints (e.g. estimate discipline = anchor
uncertainty labelling); fuse approval is not adoption, and Babb claims must
not upgrade it.

### §15 Migration
Declared breaks are named rows; migration produces a loss report; unmodelled
≠ agreement. Prototype journal → weld: reference-JSON records migrate as
reported material with loss report (broad grants, blob totals, template
identity all named unmodelled or lossy), promoted only by enacted acts with
authority. The flashed bundle REL-001 remains preserved evidence; migration
never rewrites it. Record-format choice (IDEA-001, owner-deferred) is a
migration/serialization decision under this section, not a kernel change.

### §16 Conformance and audit gate
Check discipline: every shipped check traces to statement + decision or is
lab-only; vectors frozen; lab probes never ship. AUD-01..09 program;
equivalence = verdict + clause + code + split digests + loss/gap objects on
stated corpus. **Babb claim gate:** Babb may claim gen-spec-2 conformance
only per named corpus/bound with denominators; until then claims are
"profile-shaped, lab-evidenced" with limits stated — exactly the labelling
the prototype already honours. Signature-census and centre gates remain
open in STREAM; Babb inherits that openness honestly.

### §17 Open items
Inherited open: per-verb exceptions/vectors, centre pilot, sample scope per
purpose kind, severance detail, secondary evidence, category conventions,
notification numerics, axis minimality, views-compose algebra, C006/C040/
DC1 parked. Babb adds its own open list (§5) without conflating the two.

### Appendix A — Decision trace
Babb decisions cite STREAM decision ids where they rely on them (d-093 seals,
d-111 F-bit, d-112 auto-acceptance, d-113 O rule, d-116/117/118 holes,
d-131 case-folding, KIND-01/02). A Babb choice contradicting a traced
decision is a declared break or a finding, never silent preference (§1.5).

### Appendix B — Verb Table and signature census
Normative, hash-bound (`9c68d02c…` in welded text). Babb bridge records cite
coordinates from this table; s/o/k/m shapes per relation constrain every
Babb purpose kind. Relation-level census, per-verb exceptions none
evidenced: Babb must not invent per-verb shape exceptions for convenience
(e.g. a punch verb with optional kind) — that requires discriminating
vector + regenerated appendix upstream.

---

## 3. The Babb creation sequence

Each step names spec sections exercised and evidence produced. Order is the
foundation order Morgen affirmed: genesis + log + fold, clock first View,
device port, reconcile, character/model last. Standing: proposal sequence;
steps 1–2 partially explored by prototype/probes (EXP-001).

1. **Genesis ritual.** Person confirms Human; template opening (owner,
   boundary, Babb profile hash + parameters, centre: generational horizon,
   reason `serves`, purpose/pace annotation, suspension mode, book
   placement, kind roots, initial grants) is judged, durably saved, reopened
   and verified before "Genesis!" is shown; failed init shows recoverable
   state, never success. Sections: §0.1 root trust, §3.2 field list, §5.7,
   §11.2/11.5, KIND-01/02 built-ins. Evidence: genesis act digest, opening
   hash, OBS row, DEV row updated with journal identity/genesis date
   (currently unknown — recorded at first export).
2. **First kinds and grants.** Kind trees declared: time (unit ms),
   work/related/break as declared classification (kind vs facet decided by
   probe, first-device proposal — not assumed), task, note, resource kinds
   as needed; device principal admitted (in-rule C) with narrow grants
   (begin/end declared kinds, NOTE, sample), human retains root/anchor/
   revoke. Sections: §8.5/8.7, §5.2–5.7, §1.4 bridge records per purpose
   kind. Evidence: bridge records with declared loss, negative vectors
   (undeclared kind 712, stranger begin 702 — probe precedent exists).
3. **Bundy clock as first View.** Begin/end phase pairs, classification
   switch as end+begin with atomicity question stated (failure between them
   visible, recoverable), pause as absence, session grouping by citation,
   totals as Reader fold (work = work + related, related separable, open
   age separate from completed totals). Sections: §2.2, §6, §7.1 gaps,
   §12 Reader labelling, Bundy lens method versioned. Evidence: legal trace
   + negative vectors (orphan end 603, duplicate 611, kind mismatch,
   incomparable clocks), OBS rows from pocket use.
4. **Device port.** T-QT Pro as senses/hands: buttons → abstract gesture
   events with occurrence capture (§4.3), display = Reader View model,
   flash = append storage with seal cadence, USB = anchor/export ritual.
   Core portable C, host-testable; port thin. Sections: §12.1 Genero
   contracts, §10 canonical/seals, §11.9 snapshots/pruning, §13 bounds.
   Evidence: reproducible build (FND-001), characterization tests, REL rows
   per flash with smoke + capture, capacity measured (FND-005).
5. **Second Babb / reconcile.** Host Babb opens child/contact board;
   exchange acts under contact grants, homomorphism-or-refuse, receiver
   admission, rivalry shown not merged away, anchors exchanged with
   uncertainty. Sections: §11.7, §7.2/7.3, §2.6 addresses, §10.4
   equivalence on stated corpus. Evidence: reconcile trace with loss/gap
   objects, Baldwin differential view, anchor ritual OBS/EXP rows.
6. **Character and model.** Voice, presence, daily shape as Reader +
   Genero; model principal under scoped grant, reported/projected default,
   enacted only where granted; nudges are projected acts cited by fresh
   enacted acts or not at all. Sections: §5.4/5.5 consent, §6.2 crossings,
   §12.1 predicates identified. Evidence: grant-scoped model trace,
   refusal surfacing in scarce voice, continuity-without-model test
   (model removed, clock/log/lenses unaffected).

## 4. Extensions Babb needs that gen-spec-2 does not legislate

Each: mechanism, proposed home (Babb profile first; STREAM amendment only if
general, with vectors). None is existing law.

### 4.1 Device time — monotonic, boot, sleep, drift, anchor uncertainty
Gen-spec-2 §9 legislates authority time via anchors; it does not legislate a
counting clock. Proposal: every device act carries monotonic ms (uint64),
boot identity, and time-tier/quality flag (T0 monotonic only, T1 wall
estimate with source+uncertainty, T2 persistent RTC, T3 disciplined —
IDEA-002, proposal). Duration folds only comparable monotonic pairs (same
boot, or bridged by stated sleep accounting); incomparable pairs are typed
gaps (§7.1), never estimated silently. Anchors record (monotonic, wall,
source, uncertainty interval, grant cited); drift is measured against host
anchors and recorded as calibration evidence; durations display floored,
never rounded up. Sleep: sleep/wake acts (sample stratum) bounding the
sleep span with RTC quality stated; deep-sleep coarse time widens
uncertainty, does not fake precision. Home: Babb profile + bridge data
fields; candidate STREAM extension: monotonic evidence fields in act data
with fold rules.

### 4.2 Pocket power states
Awake / asleep-on-battery / dead-or-removed / charging-USB are port states,
distinct from board lifecycle (§4) and clock pause. Proposal: power
transitions are sample acts where observable; unobservable death is
discovered at next boot as interrupted interval + typed gap, person chooses
resume/close-as-interrupted; charging/USB is the anchor/export/verify
ritual. Battery level is sample data (GPIO 4 on DEV-001), never authority.
Home: device profile parameters + Reader states; no kernel change.

### 4.3 Gesture occurrence
Boundary time is first stable press edge, debounce-corrected; commit time
(classifier decision after double/hold windows) recorded separately;
interval uses occurrence. Both carried in act data; Reader can show the
delta. Ambiguous-gesture atomicity (switch = end+begin) needs a stated
failure semantics: partial transition is visible and recoverable, never
silent success. Home: Babb profile bridge records; candidate extension:
occurrence/commit as named data fields with fold precedence.

### 4.4 Capacity and flash
Population bounds declared in profile (§13.1) with fail-closed refusal
beyond them; segmented append storage, CRC-last torn-write detection,
recovery to last good record saying so; warn thresholds; export-and-archive
only after host confirms export hash; pruning only over sealed prefix with
seal + snapshot retained (§11.9). Record format (binary + JSONL export
recommended, IDEA-001) remains owner-deferred — the weld constrains it
(canonical acts, digests, versioning) without deciding it. Capacity stated
in transitions/days, measured, in registers (FND-005).

### 4.5 Physical possession authority
Holding the device is root-trust evidence at the port, not a kernel grant.
Proposal: possession + deliberate gesture may *request* acts under the
device principal's existing narrow grants; export, anchor acceptance, and
grant changes require stated confirmation rituals, each recorded; lost
device = revoke device grants + scoped-force close its board (§4.3), books
dispositioned (§4.4), completed acts stand. Authentication of the human
remains outside kernel (§0.1); Babb must never display possession as proof
of named identity. Home: Babb profile + Genero identity contract (§12.1).

### 4.6 Smaller extensions, named
Session/day semantics (explicit session acts vs inferred Sessions lens;
"today" needs anchor or manual boundary, neither faked); classification
relation RELATED ⊂ work declared in View method or kind tree, decided by
probe; heartbeat/liveness samples for Board; `.babbrc`/trade packs as
authored profile compositions (§11.3) with hash identity; engine/budget
fields (P-06) as conserved token kinds under §8, not new kernel fields.

## 5. Open owner decisions, in dependency order

1. **Board topology**: root Babb + child board per device/concern, or one
   board with device principals? (Gates grants, reconcile, §12.1 writer.)
2. **Classification representation**: work/related/break as kinds, facet, or
   View method — decided by probe evidence, then adopted. (Gates Bundy
   bridge records.)
3. **Session/day shape**: explicit sessions, day boundary rule, today
   totals. (Gates clock View and Cooper dial.)
4. **Reported time**: accepted under §6 promotion, or refused entirely in
   Babb profile? (Gates import/model observation paths.)
5. **Record format** (IDEA-001, already deferred): binary + JSONL vs JSON
   vs mirror, within §10/§15 constraints. (Gates journal implementation.)
6. **Model grant shape**: default strata, uses/expiry bounds, consent
   numerics for borrowed intelligence. (Gates step 6.)
7. **Conformance ambition**: lab-evidenced profile claims only, or full
   AUD-gated conformance corpus for Babb kernel? (Gates claim language and
   effort; centre/census gates inherited open either way.)

Nothing in this weld adopts itself. Gen-spec-2 law stands as adopted;
Babb profile, extensions, and sequence await Morgen's decisions above,
one at a time.
