"""Profile A authority experiment against the patched Python reference.

This is a fixture-based experiment, not an initializer or production journal.
"""
from stream_kernel.kernel import Act, Kernel, OPEN, Phase, Profile, Scope, Stratum
from test_kernel import opening
from bundy_view import project, project_logical_anchors

board = "personal"
scope = lambda: Scope(OPEN, OPEN, board, OPEN, OPEN)
profile = Profile(name="profile-a", version="1", author="human")
genesis = opening(
    board=board,
    owner="human",
    horizon="generational",
    horizon_deadline=OPEN,
    suspension_mode="suspend-while-holding",
    purpose="Babb personal stream",
    pace="as-needed",
    profile=profile,
    params={},
    units={"work": "unit", "related": "unit", "break": "unit"},
    placement={},
    owner_grant={"actions": {"grant"}, "scope": scope(), "placement": OPEN},
    initial_grants=[{"holder": "babb", "actions": {"begin", "end", "anchor"},
                     "scope": scope(), "placement": OPEN}],
)
kernel = Kernel()


def apply(act, expected):
    verdict = kernel.apply(act)
    print(f"{act.kind} by {act.actor}: accepted={verdict.accepted} code={verdict.code}")
    assert verdict.accepted is expected, verdict
    return verdict


apply(Act("genesis", "human", board, data=genesis), True)
print("Profile A hash:", profile.hash)
apply(Act("anchor", "babb", board, data={"jump": 1}), True)
assert kernel.boards[board].clock == 1
for label, start, end in (("work", 0, 25), ("related", 25, 30), ("break", 30, 40)):
    roles = {"s": "babb", "o": board, "k": label}
    apply(Act("begin", "babb", board, verb="OPEN", phase=Phase.BEGIN,
              roles=roles, data={"key": label + "-1", "session": "session-1", "boot": "boot-1", "tick": start}), True)
    apply(Act("end", "babb", board, verb="OPEN", phase=Phase.END,
              roles=roles, data={"key": label + "-1", "session": "session-1", "boot": "boot-1", "tick": end}), True)
view = project(kernel.history, "session-1")
assert view["totals"] == {"work": 25, "related": 5, "break": 10}
assert view["work_total"] == 30 and not view["anomalies"]
print("projected accepted intervals:", view["totals"], "work total:", view["work_total"])
refused = apply(Act("begin", "babb", board, verb="OPEN", phase=Phase.BEGIN,
                    roles={"s": "babb", "o": board, "k": "unknown"},
                    data={"key": "unknown-1"}), False)
assert refused.code == 712
refused = apply(Act("begin", "stranger", board, verb="OPEN", phase=Phase.BEGIN,
                    data={"key": "work-2"}), False)
assert refused.code == 702
refused = apply(Act("suspend", "babb", board), False)
assert refused.code == 702
print("Experimental only: physical clock anchoring, authentication and persistent wire remain untested.")

# Probe whether an interval key alone protects a classification mismatch.
probe = Kernel()
assert probe.apply(Act("genesis", "human", board, data=genesis)).accepted
assert probe.apply(Act("begin", "babb", board, verb="OPEN", phase=Phase.BEGIN,
                       roles={"s": "babb", "o": board, "k": "work"},
                       data={"key": "mismatch-1", "session": "session-2", "boot": "boot-1", "tick": 0})).accepted
mismatch = probe.apply(Act("end", "babb", board, verb="OPEN", phase=Phase.END,
                           roles={"s": "babb", "o": board, "k": "break"},
                           data={"key": "mismatch-1", "session": "session-2", "boot": "boot-1", "tick": 10}))
print("different end classification accepted:", mismatch.accepted, "code:", mismatch.code)
if mismatch.accepted:
    mismatch_view = project(probe.history, "session-2")
    assert mismatch_view["anomalies"][0][0] == "kind-mismatch"
    assert mismatch_view["work_total"] == 0
    print("Bundy correctly marks the mismatch and excludes it from totals")

# A separately isolated comparison of the named START coordinate. Reported
# records are record-only in this reference; acceptance alone does not prove
# they produce a pairable live interval or authorize an enacted clock.
reported = Kernel()
assert reported.apply(Act("genesis", "human", board, data=genesis)).accepted
reported_roles = {"s": "babb", "o": board, "src": "babb", "k": "work",
                  "m": {"type": "void"}}
for phase, delta in ((Phase.BEGIN, 1), (Phase.END, 25)):
    anchor = reported.apply(Act("anchor", "babb", board, data={"jump": delta, "boot": "boot-1"}))
    assert anchor.accepted
    verdict = reported.apply(Act("act", "babb", board, verb="START", phase=phase,
                                 stratum=Stratum.REPORTED, roles=reported_roles,
                                 data={"key": "reported-1", "session": "session-r",
                                       "boot": "boot-1"}))
    print("reported START", phase.name.lower(), "accepted:", verdict.accepted, "code:", verdict.code)
    assert verdict.accepted
reported_view = project_logical_anchors(reported.history, "session-r")
assert reported_view["work_total"] == 25 and not reported_view["anomalies"]
print("reported interval view:", reported_view["work_total"], "logical ticks")
assert reported.boards[board].intervals == {}
orphan = reported.apply(Act("act", "babb", board, verb="START", phase=Phase.END,
                            stratum=Stratum.REPORTED, roles=reported_roles,
                            data={"key": "missing-reported"}))
assert not orphan.accepted and orphan.code == 603
assert reported.apply(Act("act", "babb", board, verb="START", phase=Phase.BEGIN,
                          stratum=Stratum.REPORTED, roles=reported_roles,
                          data={"key": "open-reported", "n": 1})).accepted
duplicate = reported.apply(Act("act", "babb", board, verb="START", phase=Phase.BEGIN,
                               stratum=Stratum.REPORTED, roles=reported_roles,
                               data={"key": "open-reported", "n": 2}))
assert not duplicate.accepted and duplicate.code == 706
print("reported phase checks: orphan and duplicate refused; no enacted interval created")
