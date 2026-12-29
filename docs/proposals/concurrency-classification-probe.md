# Probe: concurrency + classification (WORK / RELATED / BREAK / PAUSE)

Date: 2026-12-29. Status: **lab probe, exploration. No final treatment
decided, no product code, no repo writes.** Morgen directed: review
kinds vs facets vs View-methods-only, fold into the concurrency probe,
do it to our best, stop short of deciding — he helps decide. Standing
labels: adopted law (gen-spec-2, Cards), owner-affirmed direction
(three primitives, strata accepted, topology D-17), proposal,
exploration. Companion: `probe.py`, `test_probe.py` — 16 tests, all
passing, critical behaviours only.

Terms: a **kind** is the singular declared type in a mark's canonical
bytes at capture (undeclared refuses, KIND-01/02). A **facet** is a
separate assertion act citing a capture (Card 4: kind singular at
capture, facets as assertions). A **View method** is a declared fold
rule; nothing stored. **Instance**: one begin/end pair; lap creates the
next instance. **Provided span**: break time granted in advance
(planned stratum) against which actual is accounted.

---

## (a) Kinds vs facets vs View-only

Same eight base spans represented three ways in the probe (project,
two overlapping tasks, related nested, related goal-only, break with
provided span, pause nested, planned work). Results:

- Kind and facet totals agree exactly: work 330, related 60, break 30,
  pause 10, work-incl-related 390 (planned excluded by strata choice).
- View-only, inferring class from shape/citation, gets work 390,
  related 40, and **cannot see break, pause, or goal-related at all** —
  they collapse into work. Shape does not carry intention. A 30-minute
  gap-shaped span could be break, pause, related, or forgotten punch;
  only a recorded claim distinguishes them.
- Retroactive reclassification (pause was really a break): facet adds
  one assertion act, original stands, fold takes latest — clean.
  Kind requires a correction/supersession act because kind sits in
  canonical begin bytes — doable, heavier, and every reader must
  implement supersession precedence. View-only reclassifies by changing
  the method: same marks, different past, no new evidence — legitimate
  only if method versions are named in every answer, and dangerous
  because history appears to change silently.
- RELATED ⊂ work is a **method** in all three representations. The
  record says "related, citing task-a" or "related, citing goal";
  whether related counts toward work, and which related (nested only?
  goal too?), is fold policy. Probe: nested 30 + goal 30 = 60;
  work-incl-related 390 either way the class is stored.

Consequences by dimension:

| Dimension | Kind | Facet assertion | View-only |
| --- | --- | --- | --- |
| Capture cost | One field, gesture must choose class at punch | Punch generic, classify later (or same gesture writes assertion) | Punch generic, never classify |
| Grants | Grant can scope by kind: device may punch break but not work; model may report related only | Grant scopes assertion acts; capture grant broader | Nothing to scope; anyone's marks reinterpreted by anyone's method |
| Books (§8) | Kinds carry units/axes; time kinds post to books directly | Books fold assertions; two-step, precedence rules needed | Books depend on method version; audit must pin method |
| Retroactive change | Correction act, supersession precedence everywhere | New assertion, latest-wins or authority-wins declared | Method change; past answers change unless prefix+method pinned |
| Multiple simultaneous classes | Impossible: singular. Work+related+mentoring needs kind explosion | Natural: many facets, many assertors, disagreement visible | Natural but unevidenced |
| Concurrency | Class known at begin; live stack display trivial | Class may arrive after end; live display provisional | Live class is a guess from shape |
| Profiles globe/space | Kind tree declared per profile; translation between profiles is declared mapping; undeclared refuses — safe, rigid | Facet vocabularies per profile/trade pack; assertions carry provenance across boards | Methods travel as code; two Babbs, two pasts — reconcile hazard |
| Failure mode | Wrong kind at capture, correction debt | Unclassified spans accumulate; assertion spam | Silent misreading (probe: break/pause invisible) |

Evidence criteria for Morgen's decision (what would settle it):
1. Must a grant ever distinguish punching work from punching break
   (device, model, employee, crew)? If yes, kind or facet; view-only
   cannot.
2. Must one span carry two classes at once (related + mentoring,
   work + on-call)? If yes, facet (or kind+facet hybrid).
3. Is classification known at the punch gesture, or often decided at
   reflect time? Gesture-known favours kind; reflect-time favours facet.
4. Must books post at capture (payroll, billing, life-support shifts
   in space) or is fold-time posting acceptable?
5. Cross-profile: must a span's class survive translation to another
   board/profile with provenance? Facet assertions carry assertor;
   kinds carry declaration; view rules carry neither.

Hybrid option (not a decision): coarse kind at capture
(`timed`/`break`-family?) + facet assertions for refinement. The probe
shows kind and facet are not rivals in totals; they differ in *when*
the claim is made, *who* may make it, and *how* it is corrected.

## (b) Archaeology of time punching — action variants catalogue

Each variant reduced to Mark / Coordinate / Declared Fold, or flagged.

1. **Begin (start, punch in, clock on).** Begin mark, run identity,
   kind/facet claim, stratum, coordinate. Synonyms are View/interface
   vocabulary over one phase; profile synonym sets declared, never
   kernel verbs. Petri-net reading: token enters place; begin = firing
   that marks a place. Commercial boards: shift-start, job-on, log-on.
2. **End (stop, punch out).** End mark citing run. End without begin =
   orphan, excluded with reason, shown.
3. **Lap / instance.** Begin while running: simultaneous end of current
   instance + begin of next, same tick, atomic pair. Probe: two 45s,
   wall 90, no gap/overlap. Variants: lap-same-kind (next instance of
   same work), lap-switch (end work, begin related — the switch),
   lap-nest (begin related *inside* work without ending it — related
   as nested lap). Atomicity failure semantics: GS2-006.
4. **Switch.** End A + begin B atomic; B may cite A (succession) or a
   goal. Distinct from nest (A continues) and from lap-same.
5. **Pause, clock stopped.** End work instance, pause interval, resume
   as new instance citing predecessor. Probe: work 110 of wall 120.
   Resume-intent is the semantics: deviation, return ASAP.
6. **Pause, clock running.** Pause interval nested inside continuing
   work. Probe: run 130, actor 120 — pause visible, work unbroken.
   Question: does nested pause subtract from work measure? Method.
7. **Pause reasons** (facet candidates, not kinds?): interruption
   (person/system), waiting (Erlang: blocked on input/approval/part),
   bodily (water, stretch — unwelcome/spontaneous), equipment,
   safety stop, comms window (space: light-time, scheduled contact),
   context-switch tax. Reason may be asserted at reflect time — facet
   shaped. Waiting vs pause vs break: waiting is work-adjacent
   (queue), pause is deviation-with-return, break is sanctioned rest.
8. **Break, deliberate, clock stopped.** Break interval between work
   instances; provided span may precede it.
9. **Break noted, clock runs.** Instant/sample mark noting break;
   no interval, totals unchanged, evidence exists (probe-verified).
   For micro-breaks below punch granularity.
10. **Break, provided span.** Planned break interval (provided 30)
    + actual punched break: fold accounts within / excess / unused.
    Probe: took 45 → excess 15; took 20 → unused 10. In-the-moment
    stated amount = planned mark written at break begin with provided
    field. Punch before span ends = early return (unused); punch
    after = excess. Excess may post to books (overtime, owed rest) —
    method/profile, possibly §8 legs.
11. **Break overrun alarm / auto-end.** Projected end mark; device
    nudges at provided expiry; auto-end would be enacted-by-device
    under grant — authority question, flagged.
12. **Related, nested.** Related interval inside task/project, cites
    the containing run. Lap-like.
13. **Related, goal-only.** Related interval citing goal/project/set,
    not nested in any current task (probe rel-goal, reported). May
    overlap unrelated work; RELATED ⊂ work method decides counting.
14. **Report (missed punch).** Reported begin/end pair after the fact,
    labelled; may cite evidence (calendar, message). Pairing mechanism
    gap: GS2-009. Partial report (only end remembered) = reported end
    + open-span disposition, never invented begin.
15. **Plan.** Projected interval; plan vs actual is Gantt fold;
    promotion to enacted only by punch citing plan.
16. **Correct.** Correction act citing mark: time shift, class change,
    void (duplicate punch), split (one span was two), merge (two spans
    were one). Split/merge are correction compositions; originals stand.
17. **Sample / heartbeat.** Instant observation, no interval: presence,
    battery, "still on this" tap. Board liveness evidence.
18. **Suspend / resume board.** Lifecycle, not clock: board suspended
    (holding vs consuming horizon), intervals inside dispositioned.
    Distinct from pause (interval-level) and power-off (port-level).
19. **Interrupted.** Power loss / crash: open span discovered at boot,
    typed gap, person chooses resume-as-new-instance or
    close-as-interrupted. Never invented duration.
20. **Handover.** End by actor A, begin by actor B citing same task —
    shift change, crew, agent takeover. Actor time vs wall coverage
    diverge here; books may transfer.
21. **On-call / standby.** Availability interval overlapping everything;
    class/facet with allocation method (fractional credit). Concurrency
    stress case.
22. **Travel / transit.** Interval between places; may be work, related,
    or neither per profile; coordinate quality changes en route.
23. **Split-shift / session boundary.** Session declaration grouping
    instances; day boundary by anchor or manual mark, never faked.
24. **Retroactive instance boundary.** "That was actually two tasks" —
    correction inserting a lap at a past tick (reported stratum).
25. **Void / annul.** Punch was accidental (pocket press): correction
    voiding instance; disposition excluded-with-reason, counts shown.

Irreducible residue: none found. Every variant is marks (phase,
stratum, kind/facet claim, citation) at coordinates, plus fold method.
What varies is *who may write which mark* (grants), *when the claim is
made* (capture vs reflect), and *which measure answers* — exactly the
kind/facet/view question.

## (c) Simplified architecture — options, not decision

The whole of timed work, compressed: **one phase pair (begin/end), one
atomic pair (lap/switch), three strata, a small class vocabulary
(work/related/break/pause + profile extensions), citations (run, goal,
plan, predecessor), provided-span accounting, and named measures.**
Everything else is synonym, facet, or method.

- Option 1, kind-led: classes are kinds; facets for reasons/context;
  methods for measures/RELATED⊂work/allocation.
- Option 2, facet-led: one `timed` kind; class as assertion facets;
  methods as above. Capture gesture writes begin + assertion together
  when class known, so UX identical; difference is correction and
  multi-class.
- Option 3, view-led: rejected by probe evidence for break/pause
  (invisible), unless paired with stored claims — at which point it is
  option 1 or 2. Recorded as explored-and-weak, Morgen may revive.
- All options: pause distinct from break (return-intent vs sanctioned
  rest); provided-span accounting in fold; synonyms in profile
  vocabulary (start/stop, punch in/out, lap, job-on/off, watch relief
  for space crews) mapping to phases, never new kernel verbs.

## (d) Two-button gesture mapping options (universal constraints)

Constraint type: two buttons, each single / double / hold = 6 gestures,
plus both-buttons = 7th. Occurrence = first stable press edge;
commit after classifier window (GS2-005). Options:

- **Mapping A, stateful minimal:** Left single = begin/end toggle
  (start/stop); Left double = lap/instance; Left hold = switch class
  cycle; Right single = pause/resume; Right double = break begin/end;
  Right hold = related nest toggle; Both = home/Bonjour. Risk: toggle
  ambiguity if state misread; display must show current instance class.
- **Mapping B, class-explicit:** Left single = work begin/end; Left
  double = related; Left hold = break; Right single = pause/resume;
  Right double = lap; Right hold = end-all/session; Both = home.
  Risk: more to memorise; gain: class claim at capture, kind-friendly.
- **Mapping C, facet-deferred:** any begin gesture punches generic
  `timed`; class chosen at end or reflect (scroll/confirm). Fewest
  gestures, weakest live display, strongest correction story.
- Universal notes: hold must not delay occurrence (edge timestamped);
  double-press window latency recorded as commit delta; pocket-press
  guard (both-hold lock?) is port policy; every gesture writes marks
  only — no gesture edits history. Industrial/space profiles remap
  synonyms and class sets onto same 7-gesture constraint; gesture map
  is profile data with hash identity, not firmware truth.

## (e) Decision-shaped questions for Morgen (max 6, dependency order)

1. Class claim timing: at punch, at reflect, or both (hybrid)? —
   gates kind vs facet.
2. Must grants distinguish class (device/model/crew punching break
   vs work)? — gates view-only out, scopes grants.
3. Pause as first-class class beside break, with reasons as facets? —
   gates vocabulary.
4. Provided-span break accounting: excess/unused merely shown, or
   posted to books (owed rest / overtime)? — gates §8 legs.
5. RELATED ⊂ work: nested-only, goal-related too, or per-method
   declared each time? — gates default method.
6. Gesture mapping A/B/C as first device profile? — gates firmware UX,
   reversible later since marks are same.

## (f) Proposed new GS2 register rows

- GS2-021 AMB: class representation (kind singular vs facet assertion)
  for timed-work classes; probe evidence attached; decision 1-2 above.
- GS2-022 EXT: provided-span accounting (planned span vs actual,
  excess/unused) as Reader method; possible §8 posting.
- GS2-023 EXT: lap/instance atomic pair semantics incl. nest vs switch
  vs same-kind; extends GS2-006 failure semantics.
- GS2-024 AMB: pause vs break vs waiting vocabulary; return-intent as
  distinguishing claim; reasons as facet vocabulary per profile.
- GS2-025 EXT: synonym sets in profiles mapping interface vocabulary
  (start/stop, lap, job-on, watch relief) to phases; no kernel verbs.
- GS2-026 AMB: auto-end / device-enacted boundary under grant
  (break expiry, safety stop) — authority shape.
- GS2-027 EXT: handover and on-call allocation methods (actor transfer,
  fractional standby credit) in method registry.

## Probe results summary

16/16 tests pass. Worked example run 330 / actor 180 / wall 180 /
peak 3. Dozens crowd (60 intervals): run 3690, wall 680, peak 8;
120-interval crowd folds cleanly, allocation (equal and priority)
sums exactly to wall. Disposition checksum holds (begins = intervals
+ open + excluded-begins; orphan ends counted separately — a small
correction to the checksum statement). Incomparable coordinates
refuse. Kind = facet on totals; view-only loses break/pause/goal-
related. Lab only; nothing here decides final treatment.
