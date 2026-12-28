"""Exploratory reference-kernel probe, not a STREAM journal writer.

Run with the pinned reference pack's conformance/ directory and its
tests/test_kernel.py on PYTHONPATH. Uses its fixture, not a product genesis.
"""
import json
import os
import tempfile

from stream_kernel.kernel import Act, ExplicitOpen, Kernel, OPEN, Phase, Profile, Scope, Stratum, act_digest
from test_kernel import opening


def submit(kernel, act, label):
    verdict = kernel.apply(act)
    print(f"{label}: accepted={verdict.accepted} code={verdict.code}")
    return verdict


kernel = Kernel()
start = opening(owner="human", purpose="Babb interval trial")
genesis = submit(kernel, Act("genesis", "human", "plant", data=start), "genesis")
if not genesis.accepted:
    raise SystemExit("Fixture-based genesis did not pass; interval probe stopped.")

# Test arbitrary metadata acceptance, not a sanctioned classification schema.
segments = [("work", 0, 25), ("related", 25, 30), ("break", 30, 40),
            ("work", 50, 55)]
recorded = []
first_begin = None
for number, (label, begin, end) in enumerate(segments, 1):
    key = f"interval-{number}"
    shared = {"key": key, "session": "session-1", "classification": label}
    for phase, tick in ((Phase.BEGIN, begin), (Phase.END, end)):
        act = Act("begin" if phase == Phase.BEGIN else "end", "human", "plant",
                  verb="OPEN", phase=phase, data={**shared, "tick": tick})
        if first_begin is None:
            first_begin = act
        result = submit(kernel, act, f"{label} {phase.name.lower()}")
        if not result.accepted:
            raise SystemExit("Probe stopped: reference kernel refused an act.")
        recorded.append({"phase": phase.name, "data": act.data})
orphan = submit(kernel, Act("end", "human", "plant", verb="OPEN", phase=Phase.END,
                            data={"key": "missing"}), "orphan end")
duplicate = submit(kernel, first_begin, "duplicate beginning")
assert not orphan.accepted and orphan.code == 603
assert not duplicate.accepted and duplicate.code == 611

# Test-only typed envelope: retains the actual genesis and every accepted act.
def encode(value):
    if isinstance(value, ExplicitOpen):
        return {"$type": "open"}
    if isinstance(value, Scope):
        return {"$type": "scope", "fields": {k: encode(v) for k, v in vars(value).items()}}
    if isinstance(value, (set, frozenset)):
        return {"$type": "set", "items": [encode(v) for v in value]}
    if isinstance(value, dict):
        return {k: encode(v) for k, v in value.items()}
    if isinstance(value, (tuple, list)):
        return [encode(v) for v in value]
    return value


def decode(value):
    if isinstance(value, list):
        return [decode(v) for v in value]
    if not isinstance(value, dict):
        return value
    if value.get("$type") == "open":
        return OPEN
    if value.get("$type") == "scope":
        return Scope(**{k: decode(v) for k, v in value["fields"].items()})
    if value.get("$type") == "set":
        return set(decode(v) for v in value["items"])
    return {k: decode(v) for k, v in value.items()}


def save_act(act):
    return {"kind": act.kind, "actor": act.actor, "board": act.board,
            "verb": act.verb, "phase": act.phase.name, "stratum": act.stratum.name,
            "roles": encode(act.roles), "grant_id": act.grant_id,
            "cites": encode(act.cites), "declared_o": act.declared_o,
            "reason": encode(act.reason), "data": encode(act.data)}


def load_act(row):
    return Act(row["kind"], row["actor"], row["board"], verb=row["verb"],
               phase=Phase[row["phase"]], stratum=Stratum[row["stratum"]],
               roles=decode(row["roles"]), grant_id=row["grant_id"],
               cites=tuple(decode(row["cites"])), declared_o=row["declared_o"],
               reason=decode(row["reason"]), data=decode(row["data"]))


def decode_lines(data):
    if data and not data.endswith("\n"):
        raise ValueError("incomplete final record")
    return [json.loads(line) for line in data.splitlines()]


with tempfile.NamedTemporaryFile(mode="w+", encoding="utf-8", prefix="babb-acts-",
                                 suffix=".jsonl") as journal:
    for act in kernel.history:
        journal.write(json.dumps(save_act(act), sort_keys=True, separators=(",", ":")) + "\n")
        journal.flush()
    journal.seek(0)
    saved = journal.read()
    entries = decode_lines(saved)
    try:
        decode_lines(saved[:-2])
        raise AssertionError("truncated record was accepted")
    except ValueError as error:
        assert str(error) == "incomplete final record"
replay = Kernel()
for entry in entries:
    result = replay.apply(load_act(entry))
    assert result.accepted, result
assert [act_digest(a) for a in kernel.history] == [act_digest(a) for a in replay.history]

# Bundy candidate: fold the replayed acts, never read the initial test inputs.
opened = {}
totals = {"work": 0, "related": 0, "break": 0}
for act in replay.history:
    if act.phase not in (Phase.BEGIN, Phase.END):
        continue
    data = act.data
    if act.phase == Phase.BEGIN:
        opened[data["key"]] = data
    else:
        begin = opened.pop(data["key"])
        assert begin["session"] == data["session"] == "session-1"
        assert begin["classification"] == data["classification"]
        assert data["tick"] >= begin["tick"]
        totals[data["classification"]] += data["tick"] - begin["tick"]
assert not opened
assert totals == {"work": 30, "related": 5, "break": 10}
print("replayed acts:", len(replay.history), "digests match")
print("replayed Bundy:", totals, "work total=", totals["work"] + totals["related"])
print("test envelope: append, reload and truncated-record detection passed")
print("Envelope includes genesis; ticks, classification and grouping remain experimental;")
print("no real persistent STREAM journal, clock anchor or independent implementation tested.")

# Compare the spec's explicit suspension vocabulary with the reference's
# legacy fixture vocabulary. No spec change or production genesis is implied.
candidate = opening(owner="human", horizon="generational", horizon_deadline=OPEN,
                    suspension_mode="suspend-while-holding",
                    profile=Profile(name="profile-a", version="1", author="human"),
                    params={})
result = Kernel().apply(Act("genesis", "human", "plant", data=candidate))
print("spec suspension vocabulary:", result.accepted, result.code, result.detail)
if os.environ.get("BABB_EXPECT_SPEC_PATCH") == "1":
    assert result.accepted
    print("experimental Profile A hash:", candidate["profile"].hash)
    for mode, expected in (("suspend-while-consuming", False),
                           ("suspend-while-holding", True)):
        probe = Kernel()
        setup = opening(suspension_mode=mode, horizon_deadline=5)
        assert probe.apply(Act("genesis", "root", "plant", data=setup)).accepted
        assert probe.apply(Act("suspend", "root", "plant")).accepted
        if mode == "suspend-while-consuming":
            assert probe.apply(Act("anchor", "root", "plant", data={"jump": 10})).accepted
        outcome = probe.apply(Act("resume", "root", "plant"))
        print(mode, "resume accepted:", outcome.accepted)
        assert outcome.accepted == expected
else:
    assert not result.accepted and result.code == 706
