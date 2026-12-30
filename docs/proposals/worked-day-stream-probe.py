#!/usr/bin/env python3
"""Probes behind worked-day-stream-mapping.md. Exploration, not conformance.

Usage: python3 worked-day-stream-probe.py <stream>/design/gen-spec-2-reference-pack/conformance
Toy setup: one owner "me" holding an OPEN grant; kinds declared at genesis.
"""
import sys

sys.dont_write_bytecode = True  # leave the STREAM checkout untouched
sys.path.insert(0, sys.argv[1])
from stream_kernel.kernel import (OPEN, Act, Kernel, Phase, Scope, Stratum,  # noqa: E402
                                  act_digest)

E, R = Stratum.ENACTED, Stratum.REPORTED
B, N, I = Phase.BEGIN, Phase.END, Phase.INSTANT
KINDS = ("work", "learn", "teach", "related", "rest", "break", "code", "note")


def genesis():
    k = Kernel()
    data = {"horizon": "standing-with-review", "reason_relation": "serves",
            "purpose": "own-time", "pace": "slow", "suspension_mode": "holding",
            "owner": "me", "horizon_deadline": OPEN,
            "units": {kind: "unit" for kind in KINDS},
            "owner_grant": {"actions": {OPEN}, "placement": OPEN,
                            "scope": Scope(OPEN, OPEN, "me", OPEN, OPEN)}}
    assert k.apply(Act("genesis", "me", "me", data=data)).accepted
    return k


def act(verb, data=None, kind_of="work", phase=I, stratum=R, m=None,
        cites=(), purpose="act", source=True, **extra):
    roles = {"s": "me", "o": "job-g07", "m": m or {"type": "void"}}
    if kind_of:
        roles["k"] = kind_of
    if source:
        roles["src"] = "device"
    roles.update(extra.pop("roles", {}))
    return Act(purpose, "me", "me", verb=verb, phase=phase, stratum=stratum,
               roles=roles, data=data or {}, cites=cites, **extra)


def run(k, label, a):
    v = k.apply(a)
    live = [key if isinstance(key, str) else key[1]
            for key in k.boards["me"].intervals]
    mark = "ok " if v.accepted else f"NO {v.code}"
    print(f"  {mark:6} {label}" + (f"   open={live}" if live else ""))
    return v


def text(value):
    return {"type": "text", "value": value}


def mine(verb, tick, phase=I, kind_of="work", purpose="act", cites=(), **data):
    """My own act: enacted, under my own grant, needing no source."""
    return act(verb, {"tick": tick, **data}, kind_of, phase=phase, stratum=E,
               purpose=purpose, cites=cites, source=False)


def punch_in(tick, kind_of="work", **data):
    return mine("RESUME", tick, B, kind_of, "begin", **data)


def punch_out(tick, kind_of="work", **data):
    return mine("RESUME", tick, N, kind_of, "end", **data)


def confirm(tick, report, kind_of, why):
    a = mine("RESUME", tick, kind_of=kind_of, cites=(report,), adjust=True)
    a.reason = why
    return a


def whole_day():
    print("THE DAY: my punches enacted, as RESUME begin/end pairs")
    k = genesis()
    run(k, "08:02 start work", punch_in(1))
    run(k, "08:05 code g-07", act("CREATE", {"tick": 2}, "code", stratum=E,
                                  m=text("g-07"), source=False))
    code = act_digest(k.history[-1])
    run(k, "09:15 interrupted: pause (D-25)", mine("SUSPEND", 3))
    run(k, "09:30 resume", mine("RESUME", 4))
    run(k, "10:40 work ends", punch_out(5))
    run(k, "10:40 learn starts", punch_in(6, "learn"))
    run(k, "11:10 learn ends", punch_out(7, "learn"))
    run(k, "11:10 back to work", punch_in(8, resumes=True))
    run(k, "12:00 work ends", punch_out(9))
    run(k, "12:00 break, 30 min stated", punch_in(10, "break", stated="30m"))
    run(k, "12:40 break ends", punch_out(11, "break"))
    run(k, "12:40 back", punch_in(12, resumes=True))
    run(k, "14:00 recalled: teach since 13:45 (report)",
        act("ACT", {"tick": 13, "effective": "13:45"}, "teach"))
    recalled = act_digest(k.history[-1])
    run(k, "15:30 code was g-11", act("SUPERSEDE", {"tick": 14}, "code", stratum=E,
                                      m=text("g-11"), cites=(code,), source=False))
    run(k, "17:30 leave", punch_out(15))
    run(k, "17:30 confirm the recalled teaching",
        confirm(16, recalled, "teach", "confirmed at punch-out"))


def confirmation():
    print("\nCONFIRMING A REPORT")
    k = genesis()
    run(k, "an agent reports work", act("ACT", {"tick": 1}, roles={"src": "agent"}))
    report = act_digest(k.history[-1])
    run(k, "I confirm it", confirm(2, report, "work", "checked"))
    run(k, "I confirm the same report again", confirm(3, report, "work", "again"))
    run(k, "confirm without adjust or reason", mine("RESUME", 4, cites=(report,)))


def guards():
    print("\nWHAT THE PAIRS GUARD")
    k = genesis()
    run(k, "punch in", punch_in(1))
    run(k, "punch in again while open", punch_in(2))
    k = genesis()
    run(k, "punch out with nothing open", punch_out(1))


def pause_encoding():
    print("\nPAUSE AS SUSPEND (D-25, GS2-031): the instance stays open")
    k = genesis()
    begin = lambda t, key, job: mine("RESUME", t, B, "work", "begin", key=key)
    run(k, "start instance i1", begin(1, "i1", "job-g07"))
    run(k, "pause: SUSPEND instant", mine("SUSPEND", 2, instance="i1"))
    run(k, "resume: RESUME instant", mine("RESUME", 3, instance="i1"))
    run(k, "pause again", mine("SUSPEND", 4, instance="i1"))
    run(k, "new instance i2, same job, i1 suspended", begin(5, "i2", "job-g07"))
    run(k, "end i2", mine("RESUME", 6, N, "work", "end", key="i2"))
    other = begin(7, "i3", "job-x")
    other.roles["o"] = "job-x"
    run(k, "new instance i3, other job, i1 suspended", other)
    run(k, "end i1", mine("RESUME", 8, N, "work", "end", key="i1"))
    k = genesis()
    run(k, "fresh log: start i1", begin(1, "i1", "job-g07"))
    run(k, "suspend i1", mine("SUSPEND", 2, instance="i1"))
    other = begin(3, "i2", "job-x")
    other.roles["o"] = "job-x"
    run(k, "other job straight after the pause", other)


def state_table():
    print("\nSTATE TABLE: each record form, keyed instances, one fixed place")
    k = genesis()
    begin = lambda t, key, kind="work": mine("RESUME", t, B, kind, "begin", key=key)
    end = lambda t, key, kind="work": mine("RESUME", t, N, kind, "end", key=key)
    run(k, "idle: start i1", begin(1, "i1"))
    run(k, "running: pause i1", mine("SUSPEND", 2, instance="i1"))
    pause = act_digest(k.history[-1])
    run(k, "paused: start i2, another kind", begin(3, "i2", "learn"))
    run(k, "running+paused: pause i2 too", mine("SUSPEND", 4, kind_of="learn", instance="i2"))
    run(k, "paused: resume i2", mine("RESUME", 5, kind_of="learn", instance="i2"))
    run(k, "running+paused: stop i2", end(6, "i2", "learn"))
    run(k, "paused: stop i1 now", end(7, "i1"))
    run(k, "  ...it ended when I paused (report)",
        act("PAUSE", {"tick": 8, "instance": "i1", "ended_at": "pause"}, cites=(pause,)))
    run(k, "idle: note", act("CREATE", {"tick": 9}, "note", stratum=E, m=text("call"),
                             source=False))


def break_case():
    print("\nBREAK: pause the work, run a rest instance, come back")
    k = genesis()
    run(k, "start work w1", mine("RESUME", 1, B, "work", "begin", key="w1"))
    run(k, "break: pause w1", mine("SUSPEND", 2, instance="w1"))
    run(k, "break: start r1, 30m provided", mine("RESUME", 3, B, "rest", "begin", key="r1",
                                                  provided="30m", sanctioned_by="me"))
    run(k, "back: end r1", mine("RESUME", 4, N, "rest", "end", key="r1"))
    run(k, "back: resume w1", mine("RESUME", 5, instance="w1"))


def pause_with_span():
    print("\nBREAK as a pause with a provided span")
    k = genesis()
    run(k, "in", mine("RESUME", 1, B, "work", "begin", key="w1"))
    run(k, "break: SUSPEND with span", mine("SUSPEND", 2, instance="w1", provided="30m",
                                             sanctioned_by="me"))
    run(k, "back", mine("RESUME", 3, instance="w1"))


def routes():
    print("\nROUTE A: ACT begin/end, reported")
    k = genesis()
    run(k, "ACT begin", act("ACT", {"tick": 1}, phase=B))
    run(k, "ACT end", act("ACT", {"tick": 2}, phase=N))
    print("\nROUTE B: ACT begin/end, enacted")
    k = genesis()
    run(k, "ACT purpose=begin", act("ACT", {"tick": 1}, phase=B, stratum=E, purpose="begin"))
    run(k, "ACT purpose=end", act("ACT", {"tick": 2}, phase=N, stratum=E, purpose="end"))
    run(k, "same verb, instant", act("ACT", {"tick": 3}, stratum=E))


def edges():
    print("\nEDGES")
    k = genesis()
    run(k, "PAUSE with nothing started", act("PAUSE", {"tick": 1}))
    run(k, "ACT, me as member, O=self", act("ACT", {"tick": 2}, declared_o=0, roles={"member": "me"}))
    run(k, "ATTEND, me as member, O=self", act("ATTEND", {"tick": 3}, declared_o=0, roles={"member": "me"}))
    run(k, "punch without a tick", act("ACT"))
    run(k, "identical punch again", act("ACT"))
    run(k, "punch without a source", act("ACT", {"tick": 4}, source=False))
    run(k, "kind not declared (holiday)", act("ACT", {"tick": 5}, "holiday"))
    run(k, "LEARN verb as an activity", act("LEARN", {"tick": 6}, "learn"))


whole_day()
confirmation()
guards()
pause_encoding()
state_table()
break_case()
pause_with_span()
routes()
edges()
