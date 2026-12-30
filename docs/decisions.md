# Decisions — confirmed vs open

ADR-style log of what has been decided in the Babb conception dialogue vs what
remains proposal. Decisions are cheap to add; move items here from
`open-questions.md` and `proposals/` only when the owner confirms.

Each entry: date — decision — who — status.

---

## Confirmed (owner approval given)

### D-01 · 2026-11-21 — Babb is a very personal agent for anyone doing consequential work
Status: **owner intent, stated plainly.**
> Not just business owners — anyone doing work that matters, day to day: tasks,
> notes, time, resources. Business buddy is the originating framing, not the
> ceiling.

### D-02 · 2026-11-21 — Babb must serve across the full resolution continuum
Status: **owner intent.**
> Rich CLI, browser, offline, 2G, intermittent/async, eventually USSD, down to
> candybar/KaiOS/ESP32-class devices. Non-negotiable. This is the architecture,
> not a feature list.

### D-03 · 2026-11-21 — The four primitives (tasks, notes, time, resources/money) are Babb's spine
Status: **owner intent.**
> Workwarrior, BitPads and BitLedger are already tangible expressions of these.

### D-04 · 2026-11-22 — All five pillars are equally critical
Status: **owner confirmation** (*"all 5 of those points are almost equally all
critical to our conception of Babb honestly"*).
> See [`pillars.md`](pillars.md). Removing any one leaves something that is not
> Babb.

### D-05 · 2026-11-22 — Babb is the continuity that borrows a model when available
Status: **owner endorsed** (continuum reframe; *"neither here nor there if we
define Babb in those states as having AI or not"*).
> Identity, memory, four-primitive spine and personality persist below both the
> channel and the engine.

### D-06 · 2026-11-22 — There is no clean line between "scripts" and "AI"
Status: **owner intent.**
> Continuum from regex+lookup → heuristics → sub-100M → frontier. Which engine
> runs is set by device and channel.

### D-07 · 2026-11-22 — Babb is defined by an invariant contract; engines are swappable
Status: **owner endorsed** (follows from D-05 / D-06).
> Engine is implementation detail; contract is Babb.

### D-08 · 2026-11-22 — `.babbrc` user-authored shortcodes, trade packs as the shared form
Status: **owner confirmation** (*"enabling users to create and assign shortcodes
and symbols is akin to customizing bashrc"*).
> Realized by STREAM Packs; see `codebook-reconciliation.md` and `concept-v2.md`.

### D-09 · 2026-11-22 — heybabb is the already-living seed to lead with
Status: **owner clarification** (*"the sensible 'babb character' repo and name
to lead with"*; X handle exists).

### D-10 · 2026-11-22 — HeavyMap platform-design work is separate from Babb's
Status: **owner instruction** (*"heavymap work for platform design is
separate"*).
> Babb references Boundaryless material from the raw sources; it does not touch
> HeavyMap's restricted registers.

### D-11 · 2026-11-21 — WORK / Tasktivity + repo-owned registers are authoritative; Linear is optional
Status: **owner decision** (per global instructions updated 2026-11-21).
> No Linear ticket is a prerequisite for Babb work.

### D-12 · 2026-12-06 — Consolidate Babb Personal Intelligence conception into `github.com/babbworks/babbs`
Status: **owner approval given** (*"putting it all in babbs for now sounds
good"*).
> This repo. Local-only until the owner pushes.

### D-13 · 2026-12-06 — Nothing is to be built from this brainstorm until a design doc is approved
Status: **owner-aligned** (follows D-05, D-07; superpowers brainstorming gate).
> Covers code, specs, protocol artifacts, pitch copy, roadmaps-as-plans.

### D-14 · 2026-12-27 — Experimental first-device preview authorized and working
Status: **owner-confirmed on device.**
> The LilyGO T-QT Pro preview (`firmware/preview/`, branch
> `design/babb-bundy-clock`) — Babb home screen and Bundy counting clock — is
> working well in hand: "our little initial babb experience of a counting
> clock and homescreen with Babb etc is working well, just a very simple
> beginning but lots more planned." This is a scoped exception to D-13 for an
> experimental preview; it is not a product approval and not a STREAM /
> GEN Spec 2 conformance claim. See OBS-001, DEV-001, REL-001 in
> `registers/`.

### D-15 · 2026-12-28 — Fresh slate: strongest Babb for T-QT Pro now; recording system installed
Status: **owner direction.**
> Build Babb as best and as strong as possible now for deployment to the
> T-QT Pro as a stable, living example of the operating vision, anticipating
> countless future devices in the seams without letting anticipation slow
> the living example. Zero in on clock functionality and time-recording
> precision. The device will get its own power source and function as a
> personal, pocketable device. Recording of everything arising — issues,
> tasks, insights, ideas, observations — imitates and transcends the
> thoroughness developed for the STREAM standard; owner tapped "Install the
> recording system as proposed" (2026-12-28). See `docs/recording.md`.
> The on-device record-format choice (IDEA-001) remains deferred, not
> decided.

---

## Proposals pending (assistant, owner has not confirmed)

### P-01 · 2026-11-23 — Interaction loop is `capture → reflect → nudge`
Source: [`concept-v1.md`](concept-v1.md) §7.
Owner note: *"not sure yet — deliberately left open."*
Status: **open**; see `open-questions.md`.

### P-02 · 2026-11-30 — Babb's architecture is a narrow-waist hourglass
Source: [`concept-v2.md`](concept-v2.md) §11.
Status: **proposal**; not objected to; not yet explicitly approved.

### P-03 · 2026-11-30 — The waist's API is three operations: `capture`, `project`, `reconcile`
Source: [`concept-v2.md`](concept-v2.md) §11.
Status: **proposal**; STREAM provides concrete names (`append`, `view`,
`seal+chain`).

### P-04 · 2026-12-01 — STREAM (= ZAKO Codebook) is Babb's canonical record format
Source: [`concept-v2.md`](concept-v2.md) §12;
[`codebook-reconciliation.md`](codebook-reconciliation.md).
Status: **proposal**; aligns with prior work (STREAM already implements this);
owner has not explicitly ratified "one codebook, not two."

### P-05 · 2026-12-01 — ww op letters become a derived view on STREAM task_codes
Source: [`codebook-reconciliation.md`](codebook-reconciliation.md).
Status: **proposal**; the direction has been endorsed in dialogue but no
migration decision has been made.

### P-06 · 2026-12-01 — Babb adds three fields over STREAM: `codebook_version`, `budget_consumed`, `engine_id`
Source: [`concept-v2.md`](concept-v2.md) §11.
Status: **proposal**; STREAM already has partial coverage (pack version pinning,
conserved token units, run profiles). May be redundant in part.

### P-07 · 2026-12-06 — `babbs` repo description is rededicated from BASICS Personal Business System
Source: this consolidation.
Status: **proposal**; local-only until owner pushes / edits GitHub settings.

---

### D-16 — Punched, reported, planned time accepted; three primitives affirmed direction

Date: 2026-12-29. Owner words: "yes punched, reported and planned time
accepted. reported time to make up for a missed punched time makes sense
of course. otherwise these three primities, other points and the one
expression look good."
Status: **owner-affirmed direction**, not adopted design. Reported time
is accepted labelled as reported, never disguised as punched; this
settles weld decision 4 (accept-and-label). Three primitives (Mark,
Coordinate, Declared Fold) + one expression in
`docs/proposals/babb-working-statement.md`; potential gen-spec-2
adjustments tracked in `registers/gen-spec-2-adjustments.md`.

---

### D-17 — Board topology: root Babb board + child boards

Date: 2026-12-29. Owner chose: "Root Babb board + child boards per
device/concern" (over one board with device principals; park offered).
Status: **owner decision, direction adopted for design**; implementation
not yet built. Staging concession: genesis creates root plus exactly one
child (this T-QT Pro); concern boards only when a concern earns one.
Settles weld decision 1; GS2-016 reconcile shape follows (many boards +
contact).

---

### D-18 — Class claimed at punch, corrected by later facet; LEARN first-class

Date: 2026-12-29. Owner chose: "class claimed at punch, corrected if
needed by later facet" (probe decision 1, hybrid). Owner added: LEARN
to be considered first-class with WORK — apprenticeship and instruction
mixing with work or occurring on its own. Association of projects /
tasks / goals / customers with punches is a later work-system layer;
purest form is user-made associations, small codes (letters/numbers)
under T-QT Pro constraints, device synced with only currently relevant
customers/work to scroll and select.
Status: **owner decision on timing; LEARN first-class under
consideration** in class-vocabulary meditation before probe decision 2.

---

### D-19 — Core primary classes: WORK, LEARN, TEACH, RELATED, PAUSE, REST

Date: 2026-12-29. Owner chose the six-primary core (over five with
TEACH as facet; park offered). Primaries kept low; primaries are about
limitations and intentions, not preferences — REST/RECHARGE is bodily
limitation, BREAK its sanctioned subvariant with provided-span facets.
WAIT/TRAVEL/CARE profile-promotable. Association selection may search a
small on-device or networked linked database by small identifiers;
buttons move through number/letter grids, select, confirm.
Status: **owner decision, direction adopted for design.**

---

### D-20 — Grants may distinguish class; default grants don't

Date: 2026-12-29. Owner chose optional class scope in grants (over
mandatory; park offered). Device/model template grants use class scope;
human root grant does not. Reclassification is a facet assertion under
its own grant; original punch stands. Probe decision 3 (pause
first-class) settled by D-19. Status: **owner decision.**

---

### D-21 — Provided-span excess/unused shown; books posting opt-in

Date: 2026-12-29. Owner chose: excess/unused REST computed and shown
by method by default; posting to books (owed rest / overtime) opt-in
per profile declaration. Status: **owner decision.**

---

### D-22 — RELATED counts toward work, nested and goal

Date: 2026-12-29. Owner chose: default method includes nested and
goal-related RELATED in work total, related separately identifiable,
method name travels with the number; other methods may declare
nested-only. Status: **owner decision.**

---

### D-23 — Gesture mapping B (8 gestures); REST/BREAK span semantics

Date: 2026-12-29. Owner: Mapping B looks good; both-buttons single
and both-buttons hold are distinct — eight gestures total. BREAK
option 1: REST punched by right hold, provided/stated span attached by
grid facet; REST may carry a stated span launching a visible timer
(View, not record); punching back in before expiry shortens it; at
expiry user is offered accept-end, which makes the record and
continues work. REST without span is plain rest, not stuck as break.
Mapping: L single WORK, L double LEARN, L hold TEACH, R single PAUSE,
R double RELATED, R hold REST, both single home/grid, both hold
session-end/lock (proposed). Lap = begin-while-running same class.
Status: **owner decision direction; View/UI details to work out.**

---

### D-24 — Assembly shape: punch-immediately floor + projected assembly

Date: 2026-12-29. Owner chose hybrid: punch always works immediately
bare; projected assembly may be prepared and cited by enacted punch;
required-where-prepared available as profile option. Sequencer
ordering/prioritization addressed after remaining decisions.
Status: **owner decision.**

---

### D-25 — PAUSE suspends; new instance begin also available

Date: 2026-12-29. Owner: "pause is suspend and resume but our
interface should allow for a new instance of work begin also."
Suspended instance lives through pause; beginning a new instance
during/after pause does not force resume or death of suspended one;
disposition offered at reflect. Status: **owner decision.**

---

### D-26 — Suspended disposition at reflect, never forced

Date: 2026-12-29. When new instance begins while one suspended, all
dispositions offered at reflect (continue suspended; ended at pause
start; ended at new begin; ended at pronouncement; converted),
none forced at new begin. Retroactive pronouncements are reported
acts citing pause mark. Status: **owner decision.**

---

### D-27 — REST selection offers regular REST or BREAK

Date: 2026-12-29. Owner confirmed correction: selecting REST shows
regular REST or BREAK; BREAK claims sanction at punch, provided span
by grid after; regular REST optional stated span, no sanction.
Status: **owner decision.**

---

### D-28 — Declared session + declared day boundary

Date: 2026-12-29. Owner chose declared session + declared day
boundary. Flagged: day/month selection, entry lists; today assumed,
other-day selection opens backdated (reported) vs future (planning)
UI logics — no running punch either, spans brought up right away;
not coding both immediately. Start: display date/time, frame entries
with visual confirmation for today. Status: **owner decision.**

---

### D-29 — Pending tray until next punch or screen sleep

Date: 2026-12-29. Owner: tray until next punch or screen sleep,
requires its own design session later. Status: **owner decision,
design session owed.**

---

### D-30 — Model reported/projected; human confirmation enacts

Date: 2026-12-29. Owner: enacted by human confirmation, batchable
with general accept (people trust AI agent work); such screens must
offer one-click view of records/summary for visual analysis and
confirmation. Status: **owner decision.**

---

### D-31 — Conformance-gated claims, profile-first build

Date: 2026-12-29. Owner chose conformance-gated claims with
profile-first build; extensions graduate via GS2 register.
Status: **owner decision.**

---

### D-32 — Stub-first crash rule + sequencer priority lanes; designer tools

Date: 2026-12-29. Owner adopted proposal: stub-first write (moment
survives as typed gap), priority lanes boundary > disposition >
anchor > assembly/facet > model proposal > sync/heartbeat, bounded
queue, loud refusal. Owner note: CLI/resulting tools need "designer"
aspects so sequencer etc. adjustable based on architecture/functions;
creating designer for numerous things proves total understanding of
design/operations. Status: **owner decision + direction.**

---

### D-33 — Own vendor repos under babbworks, pinned by hash

Date: 2026-12-29. Clean-slate owner decision: obtain firmware/vendor
sources into pristine mirror repos under babbworks (upstream URL,
revision, date, hash, licence in README; no silent modifications;
patches as marked branch/patch in babb-pi), pin by commit hash;
external downloads only to update mirrors deliberately, never
build-time dependency. First: LilyGO T-QT 230f0c0. Settles issue #1
mechanism; claim pinned inputs. Status: **owner decision.**

---

### D-34 — Binary journal on device, JSONL export; grid UI yes

Date: 2026-12-29. Owner chose binary journal + JSONL export
(settles issue #10 / IDEA-001) and directed grid UI coding.
Status: **owner decision.**

---

### D-35 — Composite lap/switch mark

Date: 2026-12-29. Owner chose composite lap mark fix after crash
probes found lap not pair-or-neither. One mark carries end+begin.
Status: **owner decision.**

---

### D-36 — Codes only on device; rename next/ to device/

Date: 2026-12-29. Owner: names on device not a startup requirement; codes-only is
higher opsec for those who want it. Names not forbidden. Rename next/ to device/ in operational update.
Status: **owner decision.**

---

### D-37 — NASA telemetry readout face style

Date: 2026-12-29. Owner chose Scenario H NASA Telemetry
Readout style for device face. Profile/entity selection simple
selection now, PIN later.
Status: **owner decision.**

---

### D-38 — babb-sync device tool, babb-app operator tool; plain language

Date: 2026-12-29. Owner: babb-sync interacts with devices;
babb-app CLI/eventually GUI creates profiles, manipulates
functional points; deep operator mode vs employee/team-leader
routine mode. UI packs distinct from STREAM packs. Face
language to suit tradesmen and farmers; CLS/EVENT/INST/FACET
rejected as user vocabulary.
Status: **owner decision.**

### D-39 — A self-directed punch is enacted; confirmation is not the default

Date: 2026-12-29. Owner words: "if a punch isnt enacted and it's a report, then
we rely on additional confriamtion for it be pronounced as encated. that may
have viable sceanrios but can't be the default because a self employed or self
directed perosn needs nobody elses's confriamtion." Their own confirmation may
come at punch out or later, for the scenarios that need it. Status: **owner
decision.**

---

### D-40 — Switching stops; pause only to return

Date: 2026-12-29. Owner words: "yes, stopped when switching, pause only when I
mean to return." Status: **owner decision.**

---

### D-41 — A plain rest pauses; its length is measured to the return

Date: 2026-12-29. Owner words: "a plain rest with no time provided pauses our
work by default and the next timestamp for resuming work would enable
measurement of rest length." Status: **owner decision.**

---

### D-42 — Hold screen: both buttons held opens to the state mark

Date: 2026-12-29. Owner words: "hold screen is okay we already had that, can be
very simple, pressing and holding both buttons would make punching in possible,
so holding both buttons would lead to the empty circle." Status: **owner
decision.**

---

### D-43 — The two-dot mark is the direction for the plain screens

Date: 2026-12-30. Two touching dots: both empty is out, left filled is clocked in,
both filled is a full punched in and out record. Owner words: "this i'm affimring
as a very good direction, we are really getting into primitive essence of things."
Status: **owner decision** on the direction; details are under study in
`proposals/ui-extension.md`.

---

### D-44 — A confirmed told time keeps its core

Date: 2026-12-30. A time told later is drawn as a ring with a core, and stays that
way after confirmation, so the record shows it was not punched at the time. Owner
words: "keep the core on confirmed told times". Status: **owner decision.**

---

### D-45 — Real initiation: owner name on the device, no PIN yet

Date: 2026-12-30. The log is started on the device through a genesis ceremony with
the owner's name picked letter by letter, shapes unfolding to the ready state, and
writes through the sequencer. No PIN is created or set; the name and a PIN imply a
later profile tool. Owner words: "i want real initaition of a log, real installation
and true sequencing"; "for now we'll keep a pin not created or set". Owner also:
"new logs and journals are fine at this point we can iterate fast". Status: **owner
decision.** The name is held in the genesis mark (seven characters).

---

**Approved 2026-12-30.** Quotes are Morgen's words from the session.

### D-46 · 2026-12-30 — Tap does the act, hold qualifies it, both buttons step out
A tap does the act. Holding the same button does it qualified (when, how long,
what kind). Both buttons step out. A hold with nothing to offer says so.
Words: "rebuild things based on this map and logic of pressesa nd holds".
Status: **owner decision** (approved as written, 2026-12-30: "approve those
decisions").

### D-47 · 2026-12-30 — In a hold list, acts sit above a bar and places below it
Titles sit on their own shaded ground so they do not read as choices.
Words: "actions versus destinations looks good"; "bolding or background shading
slightly so it's clear they are not part of the menu options".
Status: **owner decision** (approved as written, 2026-12-30: "approve those
decisions").

### D-48 · 2026-12-30 — A record is corrected by a later statement, previewed first
The correction is reported and then confirmed; the original entry stays. The
result is shown before anything is written.
Words: "start correcting a record with a preview before it writes".
Status: **owner decision** (approved as written, 2026-12-30: "approve those
decisions").

### D-49 · 2026-12-30 — Rest can have a length, a pause can be named a break, and Babb may ask "still in?"
Extends D-27 and D-41. Nothing ends by itself. The 120-minute threshold for asking
is the assistant's choice and untested.
Words: "build still working and rest length"; "provide for user to easily
designate pause as break".
Status: **owner decision** (approved as written, 2026-12-30: "approve those
decisions").

### D-50 · 2026-12-30 — The main screen is a clock and your record at once
Hours in the left circle, minutes in the right; the fill shows the record. The
right ring fills over each minute, in white. Start and pause times are dim so they
do not compete with the clock.
Words: "build A with the filling ring"; "agreed to 1 and 2".
Status: **owner decision** (approved as written, 2026-12-30: "approve those
decisions").

### D-51 · 2026-12-30 — One meaning per colour; the kind shows as an icon at top left
White: work and the passing minute. Purple: TEACH. Blue: LEARN. Amber: rest
counting down. Green: BREAK. The kind word at bottom right stays white. The top
line is not spent on the kind's name.
Words: "resume wind down timer is same blue as our teach or learn so a small
conflict"; "it may not make sense to lose our top bar to the word"; "keep that
same" (the bottom-right word).
Status: **owner decision** (approved as written, 2026-12-30: "approve those
decisions").

### D-52 · 2026-12-30 — Looks and pulses are a growing set, to be settled by research
They are provisional in name and number. Power use and extreme use cases, measured
on the bench and with users, shape them. No power figures exist yet. The defaults
(LEFT EDGE, ICON BEAT) are the assistant's proposal. See
[`proposals/face-options.md`](proposals/face-options.md).
Words: "we dont' have to chose we can grow a menu"; "shaped, abelled etc based on
realy research and bench studies".
Status: **owner decision** (approved as written, 2026-12-30: "approve those
decisions").

### D-53 · 2026-12-30 — While paused, a coloured ring replaces the word
With a rest length or a break, the top line shows only the time and the kind icon
stays. With neither, the ring is grey and the line says REST. Colour alone is weak
in sunlight and for colour-blind users; to be tested.
Words: "doall those changes".
Status: **owner decision** (approved as written, 2026-12-30: "approve those
decisions").

### D-54 · 2026-12-30 — The log keeps click time; wall time is declared beside it
Each entry holds milliseconds since power-up and which power-up. Durations come
only from these. Setting the clock is its own entry and rewrites nothing. This
records the existing device design (`device/docs/09-reliable-experience.md`).
Words: "are we sure the log stories based on wall clock".
Status: **owner decision** (approved as written, 2026-12-30: "approve those
decisions").

### D-55 · 2026-12-30 — With a rest length set, the top line shows the return time
Refines D-53. The ring already shows how far the rest has run, so the line says
when to be back (`TO 07:52`) in place of the time elapsed. A break with no length
still shows the time elapsed.
Words: "yes show the return time".
Status: **owner decision.**

### D-56 · 2026-12-30 — RELATED and TRAVEL are offered, each declared in the log
RELATED shows as a hollow ring and TRAVEL as a wedge pointing on, both in white.
A log opened before them gets the two declarations as new entries at the next
start; nothing earlier changes. TRAVEL is counted in the TODAY total and also
shown on its own line (a choice made in building, open to change).
Words: "yes, build RELATED and TRAVEL with the three-second stamp with log declrations".
Status: **owner decision** (the icons and the total are proposals).

### D-57 · 2026-12-30 — After an entry, its stamp shows for three seconds
The top line gives the gen-spec-2 verb and two Braille cells, two header bytes
unchanged: position, then phase, estimate, roles and even parity. Gen-spec-2 13
takes header parity from alpha/beta-one; the bit layout is v0.1c 2.5 with v0.1d
beta-one 4.1. A byte shows as the cell U+2800 + byte, the Braille view STREAM's
Reader uses. The Reader still lays byte 2 out as v0.1b did, so second cells differ. Punch in and punch out both read RESUME: the
phase (begin, end) is in the second cell.
Words: "our wordings should come from gen spec 2"; "intention was to derive the
braille stamp".
Status: **owner decision** (the reading of the layout is a proposal).

### D-58 · 2026-12-30 — Interface choices gather in one settings list
First one wanted: after OUT, whether the screen goes back to the first kind (WORK)
or keeps the kind just recorded. It goes back today. More such choices are added
into the same list over time. Built as `SETUP` in the menu, list `SETTINGS`, first row `AFTER OUT`: `WORK`
(as before, the default) or `SAME KIND`. A device setting, not a log entry.
Words: "another option we'll need is whether after \"out' is selected for any kind
of entry, the screen returns to first entry which is often work or it shows again
the entry type that was just performed".
Status: **owner decision** (the need; the list's form is open).

**Not decided yet:** whether the first press on a dark screen only wakes it (the
screen is held on for testing); how old entries are archived as the journal fills;
where real weather would come from (the sky looks are simulated).

---

## Retired / Superseded

*(none yet)*

---

## How to update this file

- Move an item from P- to D- only on explicit owner approval. Note the date and
  the owner's own words when short enough.
- Never silently change a D- entry. Strike through in place and add a new
  entry with the new decision.
- If an item is retired without a replacement, move it to **Retired / Superseded**
  with a date and a one-line reason.
