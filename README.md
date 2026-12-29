# babbs — Babb Personal Intelligence

**Status:** active design archive with an owner-authorized experimental LilyGO
preview under `firmware/preview/`. The preview does not make the broader Babb
design production-ready or claim STREAM / GEN Spec 2 conformance. Confirmed
owner decisions are recorded separately from open proposals.

---

### 📄 Recent Research

> **Babb — For the World and the Universe** &nbsp;·&nbsp; *visionary white paper, v1, 2026-12-06*
>
> An eight-page vision of Babb as a companion for anyone doing consequential work —
> from fibre-connected offices to intermittent rural villages, from field crews at the
> edge of infrastructure to astronauts and settlers off-world, down to the extreme
> case of a programmable calculator.
>
> &nbsp;&nbsp;**→** [**Read the PDF**](docs/whitepaper/babb-for-the-world-and-the-universe-v1.pdf)
> &nbsp;·&nbsp; [Markdown source](docs/whitepaper/babb-for-the-world-and-the-universe-v1.md)
> &nbsp;·&nbsp; [`docs/whitepaper/`](docs/whitepaper/)

---

This repo is the design home for **Babb**, the personal agent that borrows a model
when one is available and keeps serving when one isn't. Babb is not a product
inside this repo — it's a conception that composes work living elsewhere in the
Babb Works organization.

## What Babb is (one paragraph)

Babb is a very personal agent for anyone doing consequential work. Its job is to
help people make progress and learn effectively day to day across tasks, notes,
time, and resources. It must serve a person through thick and thin at the highest
and lowest resolution available given their circumstances — rich CLI, browser,
offline, 2G, intermittent, eventually USSD, down to candybar/KaiOS/ESP32-class
devices. Babb is **not the model** — Babb is the continuity that borrows a model
when one is available. Identity, memory, the four-primitive spine and the
personality persist below both the channel and the engine.

## Where Babb's parts live

- **The waist (protocol):** `github.com/babbworks/stream` — the Rust kernel, packs,
  and codec that implement the append-only act-log at the heart of Babb. The waist
  is not Babb; the waist is what every Babb reads and writes.
- **The existing character (heybabb-era):** `github.com/babbworks/babb-state` — the
  voice, personality, and response templates for the heybabb CLI as shipped today
  (*"Hey. I'm Babb."*). Treated here as prior art for the character question.
- **The already-living seed:** `github.com/babbworks/heybabb` — the offline-first
  CLI that compiles knowledge offline and runs with an optional model. The
  conception here is the generalized form heybabb is already a case of.
- **The data substrate:** `github.com/babbworks/warrior` (and `workwarrior`) — the
  four primitives (task/time/note/ledger) made concrete.
- **The composed OS:** `github.com/babbworks/mobileos/ZAKO` — the sovereign mobile
  OS that composes BitPads/BitLedger and names Babb Cat as a distribution.
- **This repo (conception):** the written synthesis of the design dialogue above.

See [`MAP.md`](MAP.md) for the full map.

## Read order

Start here if you are picking this up cold:

1. [`docs/concept-v1.md`](docs/concept-v1.md) — the original Nov 21–22 conception.
2. [`docs/concept-v2.md`](docs/concept-v2.md) — the Nov 23 – Dec 6 extension
   (ZAKO findings, waist architecture, STREAM-is-the-waist, character question).
3. [`docs/journey.md`](docs/journey.md) — the eight-phase narrative of how we got here.
4. [`docs/pillars.md`](docs/pillars.md) — the five pillars, canonical and short.
5. [`docs/codebook-reconciliation.md`](docs/codebook-reconciliation.md) — the
   ww ↔ ZAKO ↔ STREAM alignment table and recommendation.
6. [`docs/decisions.md`](docs/decisions.md) — what the owner has confirmed vs
   what is still proposal.
7. [`docs/open-questions.md`](docs/open-questions.md) — the live threads.
8. [`docs/naming.md`](docs/naming.md) — the seven near-names and what each is.
9. [`docs/proposals/babb-bundy-first-device.md`](docs/proposals/babb-bundy-first-device.md)
   — Babb's first device: genesis and Bundy Clock, with GEN Spec 2 mapping
   and probe evidence.
10. [`docs/recording.md`](docs/recording.md) and [`registers/`](registers/)
    — how everything arising is recorded; evidence registers (OBS, DEV,
    REL, FND, IDEA, EXP).
11. Foundation proposals (2026-12-28/29, owner-liked direction, not adopted):
    [`babb-gen-spec-weld.md`](docs/proposals/babb-gen-spec-weld.md) — gen-spec-2
    welded with Babb's needs, section by section;
    [`time-lenses-stocktake.md`](docs/proposals/time-lenses-stocktake.md);
    [`master-lens-exploration.md`](docs/proposals/master-lens-exploration.md);
    [`kernel-primitives-rehearsal.md`](docs/proposals/kernel-primitives-rehearsal.md).
12. [`docs/proposals/`](docs/proposals/) — candidates to react to. Nothing in
    this folder is decided.

## What is deliberately not in this repo

- No specs or protocol artifacts. Those live in `stream` and `ZAKO`.
- No production implementation. `firmware/preview/` is an experimental device
  prototype, not an approved product or protocol implementation.
- No pitch/marketing copy. Audience is the owner and the next agent.

## How to keep this healthy

- New synthesis goes in `docs/` once it's reacted to; candidate synthesis goes
  in `docs/proposals/`.
- Everything arising — issues, insights, ideas, observations — is recorded
  same-day per [`docs/recording.md`](docs/recording.md); evidence lives in
  [`registers/`](registers/), work in GitHub issues.
- Owner decisions get logged in `docs/decisions.md` with their date.
- When the dialogue retires an idea, strike it in place with a date and a reason;
  do not delete.
- Never mark anything "approved" that the owner has not approved.

---

*Repo rededicated to Babb Personal Intelligence on 2026-12-06. The earlier
`babbs` README ("Personal Business System based on the BASICS Protocol") stated
a related but narrower intention; this repo's current scope is the agent that
sits above the BASICS-era tools.*
