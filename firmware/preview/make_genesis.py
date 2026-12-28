"""Generate Babb's experimental genesis from the pinned reference model."""
from pathlib import Path

from stream_kernel.kernel import Act, OPEN, Phase, Profile, Scope, Stratum, canonical_bytes
from test_kernel import opening

board = "personal"
scope = lambda: Scope(OPEN, OPEN, board, OPEN, OPEN)
profile = Profile(name="profile-a", version="1", author="human")
data = opening(
    board=board, owner="human", horizon="generational", horizon_deadline=OPEN,
    suspension_mode="suspend-while-holding", purpose="Babb personal stream",
    pace="as-needed", profile=profile, params={},
    units={"work": "unit", "related": "unit", "break": "unit"}, placement={},
    owner_grant={"actions": {"grant"}, "scope": scope(), "placement": OPEN},
    initial_grants=[{"holder": "babb", "actions": {"begin", "end", "anchor"},
                     "scope": scope(), "placement": OPEN}],
)
def encode(act):
    return canonical_bytes(act.canonical()).decode()


record = encode(Act("genesis", "human", board, data=data))
anchor = encode(Act("anchor", "babb", board,
                    data={"boot": "boot-placeholder", "jump": 123456789}))
roles = {"s": "babb", "o": board, "src": "babb", "k": "kind-placeholder",
         "m": {"type": "void"}}
def boundary(phase):
    return encode(Act("act", "babb", board, verb="START", phase=phase,
                      stratum=Stratum.REPORTED, roles=roles,
                      data={"boot": "boot-placeholder", "key": "key-placeholder",
                            "session": "session-placeholder"}))

target = Path(__file__).with_name("src").joinpath("genesis_record.h")
lines = ['#pragma once']
for name, value in (("GENESIS_RECORD", record), ("ANCHOR_RECORD", anchor),
                    ("BEGIN_RECORD", boundary(Phase.BEGIN)),
                    ("END_RECORD", boundary(Phase.END))):
    lines.append('const char ' + name + '[] = R"GEN(' + value + ')GEN";')
target.write_text("\n".join(lines) + "\n")
