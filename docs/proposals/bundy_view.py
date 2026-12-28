"""Experimental Bundy projection over already-accepted reference acts.

Tick and boot fields are provisional adapter data, not claimed GEN Spec 2
clock anchors. No durations are inferred across boots or missing boundaries.
"""
from stream_kernel.kernel import Phase, act_digest, compiled_coordinate

KINDS = ("work", "related", "break")


def project(acts, session, clock_by_digest=None):
    totals = {kind: 0 for kind in KINDS}
    opened = {}
    ambiguous = set()
    anomalies = []
    completed = []
    for act in acts:
        if act.phase not in (Phase.BEGIN, Phase.END):
            continue
        data = act.data
        if data.get("session") != session:
            continue
        key = data.get("key")
        kind = act.roles.get("k")
        ref = act_digest(act)
        if not isinstance(key, str) or kind not in KINDS:
            anomalies.append(("invalid-identity-or-kind", ref))
            continue
        if act.phase == Phase.BEGIN:
            if key in ambiguous:
                anomalies.append(("duplicate-begin", ref))
            elif key in opened:
                anomalies.append(("duplicate-begin", ref))
                del opened[key]
                ambiguous.add(key)
            else:
                opened[key] = act
            continue
        if key in ambiguous:
            anomalies.append(("ambiguous-end", ref))
            ambiguous.remove(key)
            continue
        begin = opened.pop(key, None)
        if begin is None:
            anomalies.append(("orphan-end", ref))
            continue
        start = (begin.data.get("tick") if clock_by_digest is None
                 else clock_by_digest.get(act_digest(begin)))
        end = (data.get("tick") if clock_by_digest is None
               else clock_by_digest.get(ref))
        if (begin.board != act.board or begin.actor != act.actor
                or begin.stratum != act.stratum
                or compiled_coordinate(begin) != compiled_coordinate(act)):
            anomalies.append(("interval-identity-mismatch", ref))
        elif begin.roles.get("k") != kind:
            anomalies.append(("kind-mismatch", ref))
        elif not isinstance(start, int) or isinstance(start, bool) or not isinstance(end, int) or isinstance(end, bool):
            anomalies.append(("invalid-time", ref))
        elif not isinstance(data.get("boot"), str) or data["boot"] != begin.data.get("boot"):
            anomalies.append(("incomparable-clock", ref))
        elif end < start:
            anomalies.append(("time-reversed", ref))
        else:
            totals[kind] += end - start
            completed.append((act_digest(begin), ref))
    return {"totals": totals, "work_total": totals["work"] + totals["related"],
            "open": [act_digest(act) for act in opened.values()],
            "completed": completed, "anomalies": anomalies}


def project_logical_anchors(acts, session):
    """Fold the reference kernel's accepted logical anchor jumps.

    This checks no real clock and is not a GEN Spec 2 device clock adapter.
    Anchors must carry a provisional boot identity; absent anchors yield no
    usable reading. Source act identity remains unchanged.
    """
    clocks = {}
    readings = {}
    for act in acts:
        boot = act.data.get("boot")
        key = (act.board, boot)
        if act.kind == "anchor" and isinstance(boot, str):
            jump = act.data.get("jump", 1)
            if isinstance(jump, int) and not isinstance(jump, bool) and jump >= 0:
                clocks[key] = clocks.get(key, 0) + jump
        elif act.phase in (Phase.BEGIN, Phase.END) and isinstance(boot, str):
            if key in clocks:
                readings[act_digest(act)] = clocks[key]
    return project(acts, session, clock_by_digest=readings)
