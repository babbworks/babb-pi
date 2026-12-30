# LAB 1 — babb-app CLI (proposal)

Standing: lab/proposal, not adopted. Builds on D-38 (babb-sync device tool, babb-app operator tool), D-17 root+child boards, PI as mould brought to device/log/collections, central reconciliation.

## Principle
One API, three faces: CLI, local browser UI, device sync. CLI is canonical for scripting/audit; browser is same operations rendered; neither edits log — both propose marks, log seals.

## Objects
- Profile: PI mould — identity, owner name, vocabulary/UI pack, kinds+countable units, codes, grants, model policy, sync endpoints.
- Board: STREAM log boundary. Root board (person) + child boards per device/concern (t-qt, money, shop).
- Subboard: scoped child with own grants/kinds, folds into parent by citation.
- Collection: tasks, notes, lists, memory — PI layer over log, citing marks.
- Deployment: profile+board manifest signed, pushed to device, version pinned, rollback = prior manifest mark.

## Commands
```
babb init --owner "Morgen"            # genesis ceremony, root board
babb profile new field --from plain   # mould from template
babb profile edit field               # kinds, units, codes, vocabulary
babb board new t-qt --parent root --kind device
babb board new money --parent root --kind concern
babb deploy field --to t-qt           # manifest sign+push via babb-sync
babb deploy --dry-run field --to t-qt # show diff, no write
babb sync t-qt                        # anchor, export, verify chain
babb log tail --board money -n 20
babb log fold --board root --today    # totals by kind/unit, pending tray
babb tray list                        # unclassified quick entries
babb tray classify 46 spent/service
babb grant nearby --scope code+place --for 1h
babb revoke grant-7
babb task add "call supplier" --due tomorrow
babb note add "gate code changed" --cite 52
babb serve --local                    # browser UI on localhost
babb export --board root --format jsonl > day.jsonl
babb verify day.jsonl                 # CRC chain, legs sum zero
```

## Deploy flow
1. Manifest: profile hash, board tree, kinds/units, grants, UI pack version.
2. Dry-run diff vs device STATUS.
3. Sign (operator identity; trust root still gap, declared).
4. Push via babb-sync serial/BLE; device stamps DEPLOYED mark citing manifest hash.
5. Failure: device keeps prior manifest, refusal loud, no partial mould.

## STREAM profile overlap
Profile = STREAM profile (kinds declared, grants scoped, bridge labelled) + PI mould (vocabulary, collections shape, model policy). One manifest, two sections; STREAM section judged by kernel rules, PI section never widens authority.

## Safety
- Deep operator mode vs routine mode (D-38): deploy/grant/revoke operator-only; punch/count/money routine.
- Silence never yes; grants scoped+expiring; revoke ends future, past marks stand.
- Every CLI write echoes mark number + stamp; --json for scripting.

## PI collection — critical content inventory
Everything PI mould carries; each item: where it lives, who may change it, how it syncs. Log seals acts; PI items are citing marks or signed manifest sections, never log edits.

| Collection | Contents | Authority / change | Sync / conflict |
|---|---|---|---|
| Identity | owner name, Babb name, genesis mark, device identities, operator identity, trust root (gap declared) | genesis ceremony, operator only | root authoritative; device copy read-only; mismatch refuses deploy |
| Memory | long-term facts, preferences learned, episodic summaries citing marks, forget marks | owner edits; model proposes reported only | merge by citation; forget = tombstone mark, both stand until owner resolves |
| Tasks | open/done, due, planned spans, recurrence, linked codes/places | routine add; done = enacted mark | both-stand conflicts; completion cites task |
| Notes | text, citations, attachments refs (CAS), pinned | routine | append versions, never overwrite |
| Lists | shopping, countable units, checklists, ordered sets | routine; unit list deployable | item-level marks; order = declared fold |
| People | names/codes, roles, nearby hello history, grants per person | operator for grants; names optional (D-36) | codes travel, names only if profile allows |
| Places | place codes, geofence labels, board-per-place | operator | label conflicts both stand |
| Codes | company/entity letter, work number, code list recent-first | operator creates, routine selects | code declaration mark; reuse refused |
| Kinds | primaries WORK/LEARN/TEACH/RELATED/PAUSE/REST/TRAVEL, declared kinds, accounting categories 7 points/28 pairs | profile manifest, define_kind | version pinned in manifest; unknown kind refuses |
| Grants | scope, expiry, delegate limits, nearby offers, revoke | operator only, scoped+expiring | revocation propagates first; silence never yes |
| Preferences | UI pack, vocabulary, colours one-meaning, hold timings, sleep, totals captions | profile edit | device-local overrides declared, not silent |
| Learning | evidence sets, patterns, candidate/confirmed rules, prediction scores, expiry/decay, distilled device rules | engine proposes; owner confirms; operator sets tiers/budget | rules versioned citing evidence; conflicts both stand; expired rules stop firing, history stands |
| Model rules | reported/projected only, rate limit, confirm-at-punch-out, mute, provider choice | operator; D-30 | policy in manifest; proposals never enact |
| Collections shape | which lists/tasks/notes a board carries, tray rules, pending classification vocabulary | profile | tray travels with board |
| Sync state | anchors, export checkpoints, archive marks, bundle hashes, last-seen per Babb | babb-sync | checkpoint cites export hash; gap typed |
| Conflicts | both-stand pairs, correction citations, resolution marks | owner resolves | never auto-merge enacted marks |
| Export | JSONL, totals fold, workbook compile, redaction profile | operator | redaction declared; hash + chain verify |

Commands per collection: `babb <collection> list|add|show|edit|forget|export`, all echo mark number; `--json` scripting; dry-run on deploy-affecting edits.


## Learning engine (own engine, proposal)

Learning is its own engine beside the log and the PI collections — not a feature of a model provider, and not the LEARN punch kind (LEARN records time spent learning; the engine learns from marks of every kind, TEACH marks included as evidence, never as inference). The log remains truth of what happened; the engine only reads marks and proposes. Nothing it produces edits the log, enacts an act, or widens a grant.

### Tiers — cheapest sufficient first
| Tier | Mechanism | Runs where | Examples |
|---|---|---|---|
| T0 Simple logs | folds, counts, windows over marks; declared methods | device + central | usual start time, tray age, totals drift, count rates |
| T1 Heuristics / scripts | owner/operator-written rules and small scripts over folds, versioned like code | central; distilled form on device | "Friday OUT ? is usually spent/service", still-in reminder thresholds |
| T2 Small LLM models | local small models for classification, summarising, naming tray items, note/task extraction | central machine / paired computer; never assumed on T-QT-class device | suggest tray category, draft episodic summary citing marks |
| T3 Complex models | large/hosted models for deep pattern-finding across boards and long windows | central only, explicit grant + budget | cross-board pattern proposals, workbook-scale analysis |

Tier is declared on every proposal. A higher tier is used only when a lower tier cannot do the job; cost, provider, and data scope are part of the proposal record. Model tiers inherit D-30: reported/projected only, human confirmation enacts, rate-limited, mutable to silence. No tier gets raw log by default — scope is a grant (board, window, kinds), scoped and expiring, silence never yes.

### Lifecycle: evidence → pattern → rule → score → expiry
1. **Evidence** — a named set of marks (board + window + kind filter), cited by mark number/hash. Evidence is never copied into a rule as unattributed fact.
2. **Pattern** — engine proposal: plain-language statement, tier, evidence citations, confidence basis, what it would change if confirmed. Standing: candidate, labelled, expires unconfirmed.
3. **Owner confirm** — only owner confirmation promotes pattern to **rule**. Confirmation is an enacted mark citing the pattern; rejection is also recorded so the engine does not re-propose silently. Silence never confirms.
4. **Rule** — versioned, scoped (board/kinds/places), with firing conditions, action limited to propose/remind/prefill — never enact, never classify silently, never grant. Rule changes are new versions citing prior.
5. **Score** — every rule prediction is scored against later marks (hit / miss / owner-overridden), fold declared; scores travel with the rule and are shown before renewal. A rule that stops predicting decays in standing automatically.
6. **Expiry / decay / revoke** — every rule carries expiry or review date; expired rules stop firing, history stands. Owner may revoke any rule at any time (revoke mark; past firings stand as marks). Forget tombstones remove memory content; rules citing forgotten evidence are flagged for review, not silently kept.

### Device distilled, central learning
- **Central machine learns**: root fold across child boards/Babbs, long windows, T1–T3 tiers, scoring, conflict queue. Conflicts both stand until owner resolves; learning never auto-merges enacted marks.
- **Device carries distilled rules only**: confirmed, scoped, expiring rule set compiled into the profile manifest (hash cited by DEPLOYED mark), small enough for T0/T1 execution offline — prefill suggestions, reminder thresholds, tray ordering. Device keeps serving with no model and no network; distilled rules propose on-face, punch still enacts.
- Deploy diff shows rule additions/removals/expiry changes at true scale before push; failure keeps prior mould, including prior rules.
- Device-local observations (firings, overrides, misses) are marks, exported with the journal, and become scoring evidence centrally. Override is data, not disobedience: repeated override lowers score and can auto-expire a rule pending owner review.

### CLI surface
```
babb learn status                 # tiers enabled, budget, rules firing/expired
babb learn patterns               # candidate patterns with evidence citations
babb learn show pattern-12        # evidence marks, tier, scope, cost, expiry
babb learn confirm pattern-12     # owner only; enacted mark citing pattern
babb learn reject pattern-12 --why "seasonal only"
babb learn rules                  # confirmed rules, scores, expiry
babb learn revoke rule-7
babb learn score rule-7           # hits/misses/overrides fold, declared window
babb learn distill --to t-qt      # compile confirmed scoped rules into manifest (dry-run diff first)
babb learn grant --tier small-llm --board money --window 90d --for 1h
```
All writes echo mark number; `--json` for scripting; confirm/revoke/grant are operator/owner actions, never routine-mode, never model-initiated.
