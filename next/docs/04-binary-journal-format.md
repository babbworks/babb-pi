# Binary journal format (D-34; v2 for D-35 composite lap, 2026-12-29)

Owner decision: binary journal on device, JSONL export. Profile-first,
not standardized STREAM wire format (D-31).

## Record layout (little-endian, append-only)
Header 16 bytes: magic `BJ` (2), version u8 (written=2, v1 readable),
type u8 (1=stub,
2=mark), payload_len u16, seq u32, prev_chain u32, reserved u16=0.
Payload, then CRC32 (IEEE) u32 over header+payload. The CRC is the
record's chain value; next record's prev_chain must equal it.

Stub payload 12 bytes: occurrence tick u64, boot_id u32. Written
first (D-32); stub without following mark recovers as typed gap.
Mark payload v2 48 bytes: tick_occ u64, tick_commit u64, boot_id u32,
instance u32, cite u32, cls/phase/stratum/sanctioned u8 each,
provided_min u16, assoc 8 bytes NUL-padded, 2 reserved bytes,
instance2 u32 at [44..47] (D-35: LAP successor; 0 otherwise).
v1 mark payload was 44 bytes (no instance2); v1 records recover
with instance2=0 and v2 records append on the same chain.
Composite lap/switch is ONE mark, phase LAP: instance ends,
instance2 begins, cls/sanctioned/provided/assoc describe the
successor, same occurrence tick -- pair-or-neither by construction
(single stub+mark write; death yields whole lap or typed gap).
Stub+mark pair = 32 + 68 = 100 bytes; capacity accounting in code
(`bj_free`, `bj_capacity_marks`); full journal refuses, never wraps.

## Recovery
Scan from offset 0 validating magic, version, type, payload length,
prev_chain, CRC. First failure stops recovery: everything after is
torn tail, reported (`torn_bytes`), never trusted. Recovery returns
to last good record. On the byte-array backend appends resume from
there; on raw NOR flash torn bytes are never overwritten and
appends resume at the next erase-sector boundary, recognised at
recovery only via a chain-valid record at that boundary
(`docs/06-device-journal-backend.md`).

## Versioning / migration
Version byte per record. Readers accept v1..v2, refuse unknown
versions by stopping
recovery at that record (never guess). A future version migrates by
exporting JSONL from the old journal and replaying into a new-format
journal; in-place rewriting of history is forbidden. Reserved fields
must be zero in v1 and are the first extension point.

## JSONL export
One JSON object per recovered mark, fields seq/occ/commit/boot/inst/
inst2/cite/cls/phase/stratum/sanc/prov/assoc. Export is derived; binary
journal is canonical on device.

## Grid UI
Character grid (0-9 A-Z - /) + prefix search over known small codes;
L1 right, R1 down, L2 left, L-hold select char, R-hold backspace,
R2 confirm candidate, both-single cancel, both-hold confirm prefix
as new code. Both-single from normal mode opens grid; confirmation
attaches assoc as tray facet (D-29). View model fits 128x128.

## Capacity (probe-measured arithmetic, 2026-12-29)
100 B/pair: 10,000 marks per MB (10,485 per MiB); at 20/50/100/200
marks/day that is 500/200/100/50 days per MB. Lap is now one mark,
not two, offsetting the 4-byte payload growth for lap-heavy days. Full table and probe
evidence: `docs/05-crash-flood-probes.md`.
