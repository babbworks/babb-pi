#!/usr/bin/env python3
"""What the reference kernel accepts for each time-logging need. Exploration,
not conformance.

Usage: full-time-logging-probe.py <ref-pack>/conformance
"""
import sys

sys.dont_write_bytecode = True  # leave the STREAM checkout untouched
sys.path.insert(0, sys.argv[1])
from stream_kernel.kernel import (OPEN, Act, Kernel, Phase, Scope,  # noqa: E402
                                  Stratum, act_digest)

ME = "owner"


def opening(boundary):
    return {"owner": ME, "units": {"work": "h", "hours": "h"}, "purpose": "own-time",
            "reason_relation": "serves", "horizon": "standing-with-review",
            "review_point": "one year", "horizon_deadline": OPEN, "pace": "slow",
            "suspension_mode": "holding",
            "owner_grant": {"actions": {OPEN}, "placement": OPEN,
                            "scope": Scope(OPEN, OPEN, boundary, OPEN, OPEN)}}


def fresh():
    k = Kernel()
    assert k.apply(Act("genesis", ME, "babb", data=opening("babb"))).accepted
    assert k.apply(Act("initiate", ME, "tqt",
                       data={**opening("tqt"), "parent": "babb"})).accepted
    return k


def punch(phase, tick, verb=32, stratum=Stratum.ENACTED, board="tqt", cites=(), **data):
    roles = {"s": ME, "o": "own-time", "k": "work", "m": {"type": "void"}}
    if stratum != Stratum.ENACTED:
        roles["src"] = ME
    return Act("act", ME, board, verb=verb, phase=phase, stratum=stratum,
               roles=roles, cites=cites, data={"tick": tick, **data})


def show(k, label, act):
    v = k.apply(act)
    print(f"{'accepted' if v.accepted else 'REFUSED ' + str(v.code):12} {label}"
          + ("" if v.accepted else f"   ({v.reason if hasattr(v, 'reason') else ''})"))
    return act


R, P = Stratum.REPORTED, Stratum.PROJECTED
B, E, I, S = Phase.BEGIN, Phase.END, Phase.INSTANT, Phase.SAMPLE

print("-- a second place: a board per project")
k = fresh()
show(k, "initiate a project board", Act("initiate", ME, "proj",
     data={**opening("proj"), "parent": "babb"}))
show(k, "punch in on the project", punch(B, 1, board="proj"))
show(k, "punch in on the device board at the same time", punch(B, 2))

print("-- more than one open stretch")
k = fresh()
show(k, "begin, named one", punch(B, 1, key="one"))
show(k, "pause it", punch(I, 2, verb=33, key="one"))
show(k, "begin, named two", punch(B, 3, key="two"))
show(k, "end two", punch(E, 4, key="two"))
show(k, "resume one", punch(I, 5, key="one"))
show(k, "end one", punch(E, 6, key="one"))

print("-- plans (projected) and doing them")
k = fresh()
plan = show(k, "plan a stretch (projected instant)", punch(I, 1, stratum=P))
show(k, "do it: enacted begin citing the plan", punch(
    B, 2, cites=(act_digest(plan),), projection_cite=act_digest(plan)))

print("-- told times and recording them once")
k = fresh()
told = show(k, "told begin (reported)", punch(B, 1, verb=96, stratum=R))
d = act_digest(told)
show(k, "OK: enacted begin recording the report", punch(B, 2, cites=(d,), records=d))
show(k, "record the same report twice", punch(I, 3, cites=(d,), records=d))
end = show(k, "told end (reported)", punch(E, 4, verb=96, stratum=R))

print("-- told times stated as instants, then recorded by the punch")
k = fresh()
for phase, label, at in ((B, "begin", 1), (E, "end", 3)):
    told = show(k, f"told {label}, as a reported instant", punch(I, at, verb=96, stratum=R, said=label))
    d = act_digest(told)
    show(k, f"OK: enacted {label} recording it", punch(phase, at + 1, cites=(d,), records=d))

print("-- a check-in")
k = fresh()
show(k, "sample while nothing is open", punch(S, 1))

print("-- correcting a closed record")
k = fresh()
a = show(k, "begin", punch(B, 1))
b = show(k, "end", punch(E, 2))
for verb, name in ((3, "SUPERSEDE"), (67, "STRIKE"), (11, "DISPUTE"), (74, "NOTE")):
    roles = {"s": ME, "o": "own-time", "k": "work", "m": {"type": "text", "value": "began earlier"},
             "noted_owner": ME, "owner": ME}
    show(k, f"{name} citing the begin", Act(
        "act", ME, "tqt", verb=verb, roles=roles, cites=(act_digest(a),),
        stratum=R if verb >= 64 else Stratum.ENACTED,
        data={"tick": 3 + verb}))

print("-- closing a project")
k = fresh()
k.apply(Act("initiate", ME, "proj", data={**opening("proj"), "parent": "babb"}))
show(k, "close it (no books on it)", Act("close_force", ME, "proj", reason="done",
     data={"disposition": {}}))
show(k, "punch in after closing", punch(B, 9, board="proj"))

print("-- hours as a quantity")
k = fresh()
show(k, "post 1 hour to a project book", Act("post", ME, "tqt", data={
    "from_boundary": "outside:clock", "to_boundary": "tqt", "kind": "hours",
    "quantity": 1, "unit": "h"}))
