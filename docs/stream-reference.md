# STREAM reference for babb-pi

What babb-pi needs from STREAM gen-spec-2, where each rule lives, and where this
device does not yet meet it. A working summary, **not normative**: the spec wins.
Written 2026-12-30 against `babbworks/stream` at `e3bdc6e` (2026-12-20).

## 1. Which text is law

| Source (path in `babbworks/stream`) | Standing |
|---|---|
| `design/gen-spec-2-reference-pack/spec/gen-spec-2.md` | **Adopted** 2026-12-18, amended in place to 2026-12-19. The law |
| `…/FREEZE.md` | Adoption record and named waivers (what is *not* evidenced) |
| `…/decisions/` | Owner answers Q1–Q57; they rank above the spec text where they conflict (§1.5) |
| `…/conformance/stream_kernel/` | Lab reference kernel. "Proposal only" by its own header; useful judge, not proof |
| `spec/versions/v0.1c.md`, `v0.1d-beta-one.md` | Wire layout that gen-spec-2 §13 leans on |
| `spec/versions/v0.1b.md`, `docs/compact-header/`, `design/stream/*.md` | **Earlier generations.** Much of `design/stream/` describes the 24 November Rust build with 64 verbs. Do not quote it as current |

Traps met so far:
- The v0.1b braille two-byte layout puts different fields in byte 2.
- beta-one §2.3 derives O as "owner differs from actor"; gen-spec-2 §2.5 reads it
  from a named role per relation (`to` destination owner, `may` beneficiary, `is`
  named thing's owner, `in` member, else boundary owner).
- A kind may not simply be used. It must be declared (§3 below).

## 2. Geometry

`c = 64F + 32S + 16M + 8O + 2R + D` (§2.1): F enacted/reported, S sign/substance,
M fact/possible, O self/other, R relation (`in` 0, `is` 1, `may` 2, `to` 3),
D into/out of. 128 positions; the 32 with M=1 and D=1 are secondary-reachable
only, by citing a live pending act (§2.8). Names are labels; the coordinate is
identity (§2.4).

Phase is separate (§2.2): sample 00, end 01, begin 10, instant 11. A sample
posts nothing and consumes nothing. An end with no live begin refuses 603 in
every stratum.

Strata (§6): enacted, reported (F=1), projected. Reported material crosses only
by promotion (an enacted act with authority, adjust and reason, once).
Projected material never crosses.

Roles (§0.2, §8.6): every act has `s` and `o` and at least one of `k`, `m`. The
shape of `m` follows the relation: `in` optional location, `is` a typed value
(text, digest, enum, ordinal or void), `may` a limit or explicit-open, `to` a
whole quantity of at least 1. Omission is never a wildcard.

### The 128 names (Appendix B)

| c | +0 … +15 |
|---|---|
| 0 | OPEN SEAL CREATE SUPERSEDE AUTHORISE SURRENDER ACCEPT SPEND ADMIT RELEASE ATTEST DISPUTE GRANT REVOKE CREDIT DISBURSE |
| 16 | NEST UNNEST DECLARE RETRACT REQUEST EXPIRE RESERVE BUDGET INVITE SPLIT ALLEGE DISAVOW DELEGATE RECALL PLEDGE ALLOT |
| 32 | RESUME SUSPEND CONFIGURE UNSET REINSTATE LOCK CHARGE DISCHARGE INTAKE RETURN GRADE DEGRADE LICENCE FORBID DRAW TAP |
| 48 | REHEARSE MOTHBALL AUTOMATE DEPRECATE APPLY LAPSE ORDER PROJECT TRIAL RECLAIM SPECIFY WAIVE OFFER WARN TENDER BILL |
| 64 | CAPTURE DISCARD JOURNAL STRIKE SHARE RESTRICT LEARN GIVE JOIN LEAVE NOTE WITHDRAW ALLOW BAR RECEIVE SEND |
| 80 | STAGE PACK ESTIMATE QUESTION ASK VOID EARMARK SAVE SCHEDULE CANCEL RECOMMEND RESCHEDULE DEPUTISE DEFER QUERY REMIND |
| 96 | ACT PAUSE START FINISH UNLOCK TRIP LOAD EXPENSE ATTEND DEPART INSPECT REJECT CLEAR DENY DELIVER PAY |
| 112 | TRY PARK AIM CONDEMN PETITION UNPETITION FETCH FORECAST BOOK RELINQUISH AGREE COMPLETE ASSIGN UNASSIGN INVOICE QUOTE |

## 3. Rules a small writer must keep

**Names (§2.4).** Folded to lower-case ASCII before anything else:
`[a-z][a-z0-9]*([-_][a-z0-9]+)*`, at most 32 characters. Units are exact case.
`open` is reserved. Outside the grammar refuses 711.

**Kinds (§8.5, §8.5a).** Declared for a board in two ways only: the opening's
unit table, or a `define_kind` act (verb DECLARE, 18) naming kind, unit and axes
(or explicit null). Otherwise any reference refuses **712**, in every phase and
stratum. Redefinition refuses. So a kind added to a log that is already open is
a `define_kind` act, never an edit of the opening.

**Authority (§5).** Fail-closed. The owner acts under a grant like anyone else.
Grant scope that names a kind needs that kind declared.

**Duplicates (§7.2).** Identical content is one act. A genuine repeat needs a
distinguishing field, or refuses 611.

**Time (§9).** Anchors only; wall clock is never truth. Anchoring needs a
scoped grant (§5.6).

**Horizon (§3.2–3.3).** Closed sets: horizon `instant`, `bounded`,
`standing-with-review`, `generational`, `parked`; reason `serves`, `refines`,
`replaces`, `contests`, `watches`; suspension `suspend-while-consuming`,
`suspend-while-holding`.

**Books (§8).** Born at the first `to` leg; a balance is a fold, never stored.
Posting needs an admitted boundary and a covering grant.

**Immutability (§10.1b).** The submitted act is the recorded act. Correction is
a later act citing the earlier one.

## 4. Refusals

Clauses are tried in this order and the first failure is the verdict (§1.6):
1 form · 2 duplicate · 3 coordinate · 4 roles and shape · 5 stratum · 6 board,
state, O · 7 phase and citation · 8 bridge effect · 9 board time · 10 authority ·
11 books, category, closure · 12 profile · 13 contact.

Codes (§10.4): 500 derivation · 600 kind/verb/phase mapping · 601 wrong pair ·
602 reuse · 603 unresolved or end without begin · 611 duplicate · 701 stratum ·
702 authority · 703 balance · 704 missing role or disposition · 705 time or
expired grant · 706 lifecycle · 707 profile · 708 contact · 710 quantity, unit or
value form · 711 canonical form · 712 category and undeclared kind.

## 5. The two header bytes

Gen-spec-2 §13 requires header parity "as in alpha/beta-one" and prints no
layout of its own. The layout is:

| Byte | Bits | Meaning | Source |
|---|---|---|---|
| 1 | 7 | 0 | v0.1c §2.5 |
| 1 | 6–0 | c | v0.1c §2.5 |
| 2 | 7–6 | phase | v0.1c §2.5 |
| 2 | 5 | estimate | v0.1c §2.5 |
| 2 | 4–1 | roles present: s o k m | v0.1c §2.5 |
| 2 | 0 | even parity over lead byte, byte 1, byte 2 bits 7–1 (mismatch 129) | beta-one §4.1 |

The device's stamp assumes a lead byte of `0xC0` (header only), which is itself
even.

**Braille.** A byte shows as the cell U+2800 + byte (dot n is bit n−1, nothing
remapped). This comes from STREAM's `labs/2026-11-30-v0-1b-direction-claude`
(owner direction, a reader "view pack"), is recorded in
`design/registers/stream-init-ledger`, and the current Reader
(`reader/python/`) and the v0.1c app render it. It is a view: the spec text does
not mention it, and it is never stored in the log.

Byte 1 is c in bits 6–0 in every generation that has two header bytes, so the
first cell matches **when** bit 7 is 0 (v0.1b uses it as a change flag; v0.1c
reserves it) **and** the same c is derived. O can differ: v0.1c and beta-one set
it when the subject's owner differs from the actor, gen-spec-2 reads it from a
role per relation. A solo log has O = 0 either way. v0.1b also names some cells
differently (32 START, 33 STOP).

**The second cell differs by generation:**

| Bits of byte 2 | 7 | 6 | 5 | 4–1 | 0 |
|---|---|---|---|---|---|
| v0.1b, as the current Reader shows | extended | opens | closes | s o k m | estimate |
| v0.1c / beta-one, as the device stamps | opens | closes | estimate | s o k m | parity |

A punch in is `0x9E` on the device and `0x5E` in the v0.1b layout.

## 6. How babb-pi maps

`device/proto-plain/tool/materialize.py` turns the journal into acts and
`src/stamp.c` derives the stamp. Keep the two in step.

| On the device | Verb (c) | Phase | Stratum |
|---|---|---|---|
| Punch in, punch out | RESUME (32) | begin, end | enacted |
| Resume | RESUME (32) | instant | enacted |
| Pause | SUSPEND (33) | instant | enacted |
| A time told after the fact | ACT (96) | instant | reported |
| Told pause | PAUSE (97) | instant | reported |
| Confirmed correction, start moved earlier | SUPERSEDE (3) | instant | enacted |
| "Still working" | RESUME (32) | sample | enacted |
| Rest length stated | SUSPEND (33) | instant | projected |
| Break claimed | SUSPEND (33) | sample | enacted |
| Kind added after opening | DECLARE (18), `define_kind` | instant | enacted |

Kinds are role `k`: work, teach, learn, related, travel. TEACH and LEARN here are
kinds, not the verbs GIVE (71) and LEARN (70). Note that a generic act at verb 33
pauses a stretch; the bridge's `suspend` purpose kind suspends a whole board.

## 7. Where babb-pi stands, honestly

Judged: a device log of 329 entries, 0 refused by `CategoryKernel` on
2026-12-30. That is a lab kernel on one log, **not conformance**.

| Gap | Rule | State |
|---|---|---|
| Clock settings are journal marks, not `anchor` acts under an anchor grant | §9, §5.6 | Known gap |
| The device runs no kernel; acts are judged afterwards on a computer | §12.1 | By design so far |
| The journal is not a STREAM wire format; the stamp is derived for display, not stored | §13 | Known gap |
| Promotion of a told time carries a citation but no stated adjust and reason | §6.2 | Not checked |
| `data.tick` is in whole seconds: two identical acts within a second would refuse | §7.2 | Risk, not seen |
| Review point is stated as "one year"; its deadline is explicit-open | §3.3 | Not checked |
| Waived at adoption: parity and size claims, production Reader, centre pilot, full vector evidence | FREEZE | Upstream |

Make no byte-size, speed or conformance claim (§13, §13.1).

## 8. What was read

In full: gen-spec-2 §0–§17 and Appendix A; Appendix B as its CSV; Q1–Q57; the
freeze waivers; v0.1c §2.4–2.5; beta-one §2.1–2.3 and §4.1; `design/stream/`
verbs-and-phases, entry-grammar, kernel-identity, authority-and-packs, the-books,
integrity-and-replay, persistent-questions, people-and-agents, one-log,
starting-inquiry; the Braille hand-off note and the bit-to-dot sheet. **Not read:** the loom, relations-and-matrix, relativity-of-data
and unfolding-kernel pages, the Rust crates, labs, the Reader, profile code and
most conformance vectors. Read these before relying on them.
