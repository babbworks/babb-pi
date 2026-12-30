#!/usr/bin/env python3
"""Judge candidate verbs for a two-button Babb with the reference kernel.
Exploration, not conformance.

Usage: verb-candidates-probe.py <ref-pack>/conformance
"""
import sys

sys.dont_write_bytecode = True
sys.argv = [sys.argv[0], sys.argv[1]]
sys.path.insert(0, sys.argv[1])
from stream_kernel.kernel import (OPEN, VERBS, Act, Kernel, Phase, Scope,  # noqa: E402
                                  Stratum, act_digest)

ME = "owner"


def opening(board):
    return {"owner": ME, "units": {"work": "h", "hours": "h"}, "purpose": "own-time",
            "reason_relation": "serves", "horizon": "standing-with-review",
            "review_point": "one year", "horizon_deadline": OPEN, "pace": "slow",
            "suspension_mode": "holding",
            "owner_grant": {"actions": {OPEN}, "placement": OPEN,
                            "scope": Scope(OPEN, OPEN, board, OPEN, OPEN)}}


VOID, TEXT = {"type": "void"}, {"type": "text", "value": "x"}
QTY = {"type": "quantity", "value": 1}
#      position, value slot, what Babb would use it for
CANDIDATES = [
    (32, VOID, "punch in"), (33, VOID, "pause"), (16, VOID, "open a project"),
    (2, TEXT, "make a new code"), (18, TEXT, "name a kind"),
    (3, TEXT, "correct an entry"), (10, TEXT, "confirm someone's entry"),
    (34, TEXT, "set a preference"), (35, TEXT, "clear a preference"),
    (66, TEXT, "private note"), (74, TEXT, "note"), (67, TEXT, "strike a note"),
    (75, TEXT, "withdraw a note"), (64, VOID, "capture now, sort later"),
    (65, VOID, "discard a capture"), (82, TEXT, "estimate"),
    (90, TEXT, "suggestion"), (114, TEXT, "aim"), (98, TEXT, "told: started"),
    (99, TEXT, "told: finished"), (97, VOID, "told: paused"),
    (88, VOID, "schedule"), (104, VOID, "attend"), (105, VOID, "depart"),
    (84, VOID, "ask"), (86, QTY, "earmark hours"), (22, QTY, "reserve hours"),
]

print(f"{'c':>3} {'verb':10} {'stratum':8} {'verdict':12} use")
for c, m, use in CANDIDATES:
    k = Kernel()
    assert k.apply(Act("genesis", ME, "babb", data=opening("babb"))).accepted
    stratum = Stratum.REPORTED if c >= 64 else Stratum.ENACTED
    roles = {"s": ME, "o": "thing", "k": "work", "m": m, "owner": ME, "noted_owner": ME,
             "destination_owner": ME, "boundary_owner": ME, "beneficiary": ME, "for": ME}
    if c & 8:  # the O bit: the effect lands on someone else
        roles.update({k_: "other" for k_ in ("owner", "noted_owner", "destination_owner",
                                              "boundary_owner", "beneficiary", "for")})
    if stratum == Stratum.REPORTED:
        roles["src"] = ME
    phase = Phase.BEGIN if c == 32 else Phase.INSTANT
    v = k.apply(Act("act", ME, "babb", verb=c, roles=roles, stratum=stratum,
                    phase=phase, data={}))
    verdict = "accepted" if v.accepted else f"refused {v.code}"
    print(f"{c:3} {VERBS[c]:10} {stratum.name.lower():8} {verdict:12} {use}")
