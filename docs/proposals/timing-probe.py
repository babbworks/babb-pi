#!/usr/bin/env python3
"""What the reference kernel does with time. Exploration, not conformance.

Usage: timing-probe.py <stream>/design/gen-spec-2-reference-pack/conformance
"""
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, sys.argv[1])
from stream_kernel.kernel import (OPEN, Act, Kernel, Phase, Scope,  # noqa: E402
                                  Stratum, act_digest)

ME = "owner"


def opening(board, **over):
    data = {"owner": ME, "units": {"work": "h"}, "purpose": "own-time",
            "reason_relation": "serves", "horizon": "standing-with-review",
            "review_point": "one year", "horizon_deadline": OPEN, "pace": "slow",
            "suspension_mode": "holding",
            "owner_grant": {"actions": {OPEN}, "placement": OPEN,
                            "scope": Scope(OPEN, OPEN, board, OPEN, OPEN)}}
    data.update(over)
    return data


def say(label, v):
    print(f"  {label:52} {'accepted' if v.accepted else f'refused {v.code}'}")


def world(**child):
    k = Kernel()
    assert k.apply(Act("genesis", ME, "babb", data=opening("babb"))).accepted
    d = opening("job", **child)
    d["parent"] = "babb"
    assert k.apply(Act("initiate", ME, "job", data=d)).accepted
    return k


def act(verb, phase=Phase.INSTANT, stratum=Stratum.ENACTED, board="job", cites=(), **data):
    roles = {"s": ME, "o": "thing", "k": "work", "m": {"type": "void"}}
    if stratum == Stratum.REPORTED:
        roles["src"] = ME
    return Act("act", ME, board, verb=verb, phase=phase, stratum=stratum,
               roles=roles, cites=cites, data=data)


def anchor(minutes):
    return Act("anchor", ME, "job", data={"jump": minutes})


print("a board with a deadline (bounded horizon, 60 ticks)")
k = world(horizon="bounded", horizon_deadline=60)
say("punch in before the deadline", k.apply(act(32, Phase.BEGIN, key="a")))
say("anchor: 90 minutes pass", k.apply(anchor(90)))
say("a new punch in after it", k.apply(act(32, Phase.BEGIN, key="b")))
say("tell what happened (reported) after it", k.apply(act(96, stratum=Stratum.REPORTED)))

print("phases")
k = world()
say("sample: a heartbeat inside a stretch", k.apply(act(32, Phase.SAMPLE)))
say("begin", k.apply(act(32, Phase.BEGIN, key="a")))
say("end", k.apply(act(32, Phase.END, key="a")))
say("projected begin: a plan", k.apply(act(32, Phase.BEGIN, Stratum.PROJECTED, key="p")))

print("pending, then answered (M bit)")
k = world()
ask = act(48)
say("REHEARSE 48 (pending punch in)", k.apply(ask))
void = act(49, cites=(act_digest(ask),), secondary_cite=act_digest(ask))
say("MOTHBALL 49 citing it", k.apply(void))
say("MOTHBALL 49 citing it again", k.apply(act(49, cites=(act_digest(ask),),
                                              secondary_cite=act_digest(ask), n=2)))

print("open then close pending pairs (another party where the verb needs one)")
from stream_kernel.kernel import VERBS  # noqa: E402
for c in (20, 22, 48, 52, 84, 90, 94, 112, 114, 120):
    k = world()
    first = act(c, stratum=Stratum.REPORTED if c >= 64 else Stratum.ENACTED)
    if c & 8:  # these put it on someone else
        first.roles.update({r: "other" for r in ("owner", "noted_owner", "beneficiary", "for")})
    if (c >> 1) & 3 == 3:  # "to" moves an amount, so it needs one
        first.roles["m"] = {"type": "quantity", "value": 1}
    v = k.apply(first)
    second = Act("act", ME, "job", verb=c + 1, stratum=first.stratum, roles=dict(first.roles),
                 cites=(act_digest(first),), data={"secondary_cite": act_digest(first)})
    w = k.apply(second)
    say(f"{c:3} {VERBS[c]:9} then {c + 1:3} {VERBS[c + 1]:11}"
        f"({'ok' if v.accepted else v.code})", w)
