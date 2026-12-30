# LAB 2 — Local browser UI (proposal)

Standing: lab/proposal. Same API as CLI; browser is rendering, not second system.

## Architecture
```
device (journal) --babb-sync--> local store (JSONL+index)
                                      |
                              babb-app API (localhost)
                               /              \
                          CLI              browser UI
                                      |
                              central sync (root fold)
```
- Local-first: works offline; central machine reconciles Babbs when reachable.
- Store: append-only JSONL authority; SQLite disposable index only.
- API: REST/JSON localhost, token in file, no cloud account.
- Browser pages mirror CLI objects: Boards, Profiles, Deploy diff, Log/Today, Tray, Tasks, Notes, Grants, Sync status.
- Two-circle faces previewed at true scale before deploy; profile editor shows kind/unit/code lists with plain words.
- Every button = one API call = one mark or one manifest; confirmation distinct; intended vs entered time shown.
- PI collections (tasks/notes/lists/memory) editable in browser, stored as citing marks, never log edits.
- Model panel: reported/projected proposals only, human confirm enacts (D-30).

## Sync/central
Child boards export signed bundles; root folds by citation; conflicts = both marks stand, correction cites; pending tray travels with board.

## PI collection pages (critical content)
Browser renders every inventory collection, same API: Identity, Memory, Tasks, Notes, Lists, People, Places, Codes, Kinds, Grants, Preferences, Model rules, Learning, Collections, Sync, Conflicts, Export.
- Each page: list + detail + citing marks + pending/conflict badges; edit = new citing mark, history visible.
- Memory page shows source citations and forget tombstones; model proposals in reported style, confirm distinct.
- People/Places show codes first, names only if profile allows (D-36); grants scoped/expiring with revoke.
- Kinds page: primaries, declared kinds, accounting 7 points/28 pairs, countable units; deploy diff preview true-scale.
- Sync page: per-Babb last anchor/export/checkpoint, typed gaps, conflict queue both-stand with owner resolution.
- Export page: format, board scope, redaction profile, hash/chain verification result.


## Learning engine page (proposal)
Browser renders the learning engine on the same API — a page, not a second system. Standing remains proposal; owner confirmation is the only promotion path.

- **Patterns queue**: candidate patterns oldest/strongest first, each with plain-language statement, tier badge (T0 logs / T1 heuristic-script / T2 small LLM / T3 complex model), evidence citations clickable to marks, scope (board/window/kinds), cost/provider for model tiers, expiry countdown. Confirm / Reject buttons distinct; confirm shows exactly what rule would fire, where, and until when, before the owner taps. Silence never confirms; unconfirmed patterns expire visibly.
- **Rules list**: confirmed rules with version, scope, score (hits / misses / owner-overrides, declared window), last firing, expiry/review date, revoke button. Decaying or expired rules shown stopped, history retained — never deleted.
- **Evidence view**: the cited marks themselves, fold method stated; forgotten evidence flagged on any rule citing it.
- **Tier & grant panel**: which tiers are enabled, budget/rate limits, active data-scope grants (board/window/kinds, expiry) with revoke; T3 complex-model use requires explicit grant shown before any run. Model output rendered reported/projected style throughout (D-30).
- **Distill/deploy**: confirmed scoped rules compiled for a device shown in the true-scale deploy diff — additions, removals, expiry changes — before push; device carries distilled T0/T1 rules and works offline with no model; central machine does the learning across Babbs and scores device firings/overrides from exported marks.
- LEARN/TEACH punch kinds appear as evidence kinds in filters, distinct from engine inference; teaching marks are never treated as the engine having learned.
