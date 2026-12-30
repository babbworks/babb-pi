# babb-field

Field/R&D communications test instrument for Babb devices. CLI `babb-field`
plus localhost browser bench. Tests device↔base and device↔device over
serial, BLE, WiFi: discovery, pairing grants, anchor/drift, export/resume,
deploy verification, nearby privacy, fault injection, soak.

Distinct from operator tools so fault injection never ships in product
binaries. Proposal standing; full plan in [PLAN.md](PLAN.md).

Law: log seals acts, silence never yes, grants scoped/expiring, conflicts
both stand, model reported/projected only, codes-first, vendor pinned.
Unobserved = inconclusive, never pass. Run records hash-sealed evidence;
findings graduate OBS/FND/GS2 same-day.

Status: plan only, no code yet. First slice P0 rig core serial:
discover/probe/capture/verify/report + read-only bench.
