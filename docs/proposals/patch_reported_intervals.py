"""Apply a local experiment, not a STREAM standard or production patch."""
import sys
from pathlib import Path

path = Path(sys.argv[1])
source = path.read_text()
old = '''            if opening and key in board.intervals:
                return Verdict.refuse(706, "interval already open")
            if not opening and key not in board.intervals:
                return Verdict.refuse(603, "end without live begin")
'''
new = '''            if act.kind == "act" and act.stratum != Stratum.ENACTED:
                # Experimental: derive record-only interval liveness from
                # accepted history, without creating enacted board effects.
                live = False
                for prior in self.history:
                    if (prior.kind != "act" or prior.board != act.board
                            or prior.stratum != act.stratum
                            or compiled_coordinate(prior) != compiled_coordinate(act)
                            or prior.phase not in (Phase.BEGIN, Phase.END)):
                        continue
                    prior_key = prior.data.get("key") or (prior.actor, compiled_coordinate(prior))
                    if prior_key == key:
                        live = prior.phase == Phase.BEGIN
            else:
                live = key in board.intervals
            if opening and live:
                return Verdict.refuse(706, "interval already open")
            if not opening and not live:
                return Verdict.refuse(603, "end without live begin")
'''
if source.count(old) != 1:
    raise SystemExit("Expected reference-kernel block not found exactly once")
path.write_text(source.replace(old, new))
