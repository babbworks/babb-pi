#!/usr/bin/env python3
"""Turn the device's marks into STREAM acts and judge them with the reference
kernel. Exploration, not conformance.

Usage: materialize.py <stream>/design/gen-spec-2-reference-pack/conformance [dump]
The dump is the device's `m` output; without one it is read from the device.
"""
import re
import sys

sys.dont_write_bytecode = True  # leave the STREAM checkout untouched
sys.path.insert(0, sys.argv[1])
from stream_kernel.category_kernel import CategoryKernel  # noqa: E402
from stream_kernel.kernel import OPEN, Act, Phase, Scope, Stratum, act_digest  # noqa: E402

PORT = ('/dev/serial/by-id/usb-Espressif_USB_JTAG_serial_debug_unit_'
        'F4:12:FA:59:DD:58-if00')
MARK = re.compile(r"MARK seq=(\d+) boot=(\d+) phase=(\d+) stratum=(\d+) cls=(\d+) "
                  r"tick=(\d+) min=(\d+) wall=(\d+) inst=(\d+) cite=(\d+) '(.*)'")
KEYS = "seq boot phase stratum cls tick min wall inst cite".split()
BEGIN, END, SUSPEND, RESUME, FACET, DISPOSITION, ANCHOR, SESSION = 0, 1, 2, 3, 4, 6, 7, 8
CLS = {0: "work", 1: "learn", 2: "teach", 3: "related", 6: "travel"}
ROOT, DEVICE = "babb", "tqt"
KIND_TERMS, OPENED = (3, 4, 5, 16, 17), 15  # logbook.h lb_term


def read_device():
    import time
    import serial
    s = serial.Serial()
    s.port, s.baudrate, s.timeout, s.dtr, s.rts = PORT, 115200, 3, False, False
    s.open()
    time.sleep(4)
    s.reset_input_buffer()
    s.write(b'm')
    out = []
    while True:
        line = s.readline().decode(errors='replace')
        if not line or line.strip() == 'END':
            return ''.join(out)
        out.append(line)


def parse(text):
    marks = []
    for line in text.splitlines():
        found = MARK.search(line)
        if found:
            mark = dict(zip(KEYS, map(int, found.groups()[:-1])))
            mark["assoc"] = found.group(11)
            marks.append(mark)
    return marks


def opening(marks):
    """The genesis act's data, from the terms the device recorded. A missing
    term raises: nothing is filled in."""
    owner = next(m["assoc"] for m in marks if m["phase"] == SESSION and m["min"] == 0)
    term = {m["cite"]: m["assoc"] for m in marks if m["phase"] == SESSION and m["min"] == 6}
    need = lambda i, code, meaning: meaning if term[i] == code else sys.exit(f"term {i}: {term[i]!r}")
    need(1, "SELF", None)
    # A kind declared before the opening closed is in its unit table; one
    # declared later is its own act (spec 8.5a), made in acts().
    order = [m["cite"] for m in marks if m["phase"] == SESSION and m["min"] == 6]
    opening_kinds = [i for i in order[:order.index(OPENED)] if i in KIND_TERMS]
    units = {term[i].lower(): need(6, "HOURS", "h") for i in opening_kinds}
    data = {
        "owner": owner,
        "units": units,
        "purpose": need(9, "OWNTIME", "own-time"),
        "reason_relation": need(10, "SERVES", "serves"),
        "horizon": need(11, "REVIEW", "standing-with-review"),
        "review_point": need(12, "1YEAR", "one year after genesis"),
        "horizon_deadline": OPEN,
        "pace": need(13, "SLOW", "slow"),
        # spec 4.2 says suspend-while-holding; the reference kernel takes only "holding"
        "suspension_mode": need(14, "HOLDING", "holding"),
        "owner_grant": {
            "actions": need(7, "ALL", {OPEN}),
            "placement": OPEN,
            "scope": Scope(OPEN, OPEN, ROOT, OPEN, need(8, "NOEND", OPEN))},
    }
    need(15, "OPEN", None)
    return owner, data


def acts(marks):
    """(mark seq, description, Act) in the order written."""
    owner, data = opening(marks)
    yield 1, "genesis: open the root board", Act("genesis", owner, ROOT, data=data)
    board = dict(data)  # same terms; the grant is bounded by this board
    board["owner_grant"] = {**data["owner_grant"],
                            "scope": Scope(OPEN, OPEN, DEVICE, OPEN, OPEN)}
    yield 1, "initiate: this device's board", Act(
        "initiate", owner, DEVICE, data={**board, "parent": ROOT})
    kind, said, fixes, punched = "work", {}, {}, {}
    opened = False
    for m in marks:
        phase = m["phase"]
        if phase == SESSION and m["min"] == 6:
            opened = opened or m["cite"] == OPENED
            if opened and m["cite"] in KIND_TERMS:
                yield m["seq"], f"declare kind {m['assoc'].lower()}", Act(
                    "define_kind", owner, DEVICE,
                    data={"name": m["assoc"].lower(), "unit": "h", "axes": None})
        if phase not in (BEGIN, END, SUSPEND, RESUME, FACET, DISPOSITION):
            continue
        told = m["stratum"] == 1
        if phase == BEGIN:
            kind = CLS[m["cls"]]
        roles = {"s": owner, "o": "own-time", "k": kind, "m": {"type": "void"}}
        data = {"tick": m["tick"] // 1000, **({"minutes_earlier": m["min"]} if told else {})}
        if phase == FACET and m["assoc"] == "STILL":
            yield m["seq"], f"still working (sample)", Act(
                "act", owner, DEVICE, verb=32, phase=Phase.SAMPLE,
                roles=roles, data={**data, "key": f"s{m['inst']}"})
            continue
        if phase == FACET and m["assoc"] == "REST":
            yield m["seq"], f"rest of {m['min']} min intended (projected)", Act(
                "act", owner, DEVICE, verb=33, phase=Phase.INSTANT,
                stratum=Stratum.PROJECTED, roles=roles,
                data={**data, "minutes": m["min"], "key": f"s{m['inst']}"})
            continue
        if phase == FACET and m["assoc"] == "BREAK":
            yield m["seq"], "pause claimed as a break (sample)", Act(
                "act", owner, DEVICE, verb=33, phase=Phase.SAMPLE, roles=roles,
                data={**data, "claim": "break", "key": f"s{m['inst']}"})
            continue
        if phase == FACET and m["assoc"] not in ("", "ATP"):
            # a correction said: a reported instant, confirmed by the next entry
            data["field"] = {"S": "start", "E": "end", "K": "kind"}[m["assoc"][0]]
            if m["assoc"][0] == "K":
                roles["k"] = CLS[m["cls"]]
            else:
                data["offset_min"] = -m["min"] if m["assoc"][1:] == "-" else m["min"]
            act = Act("act", owner, DEVICE, verb=96, phase=Phase.INSTANT,
                      stratum=Stratum.REPORTED, roles={**roles, "src": "owner"}, data=data)
            said[m["seq"]] = act_digest(act)
            fixes[m["seq"]] = (m["assoc"][0], roles["k"])
            yield m["seq"], f"said: {data['field']} corrected", act
            continue
        if phase == FACET and m["cite"] in fixes:
            field, fixed_kind = fixes[m["cite"]]
            target = punched.get((m["inst"], "E" if field == "E" else "S"))
            records = said[m["cite"]]
            yield m["seq"], f"confirmed: {field} corrected (SUPERSEDE)", Act(
                "act", owner, DEVICE, verb=3,
                cites=(target, records) if target else (records,),
                roles={**roles, "k": fixed_kind, "owner": owner,
                       "m": {"type": "text", "value": "corrected"}},
                data={**data, "records": records})
            continue
        if told and phase == FACET and not m["cite"]:
            # a statement: a reported instant, recorded by whatever confirms it
            act = Act("act", owner, DEVICE, verb=96, phase=Phase.INSTANT,
                      stratum=Stratum.REPORTED, roles={**roles, "src": "owner"}, data=data)
            said[m["seq"]] = act_digest(act)
            yield m["seq"], f"said: {kind}, {m['min']} min earlier", act
            continue
        cites = (said[m["cite"]],) if m["cite"] in said else ()
        if cites:
            data["records"] = cites[0]
        if phase == FACET and cites:
            # a start moved earlier: a later entry, never an edit (8.1)
            act = Act("act", owner, DEVICE, verb=3, cites=cites,
                      roles={**roles, "m": {"type": "text", "value": "started earlier"},
                             "owner": owner}, data=data)
            yield m["seq"], "confirmed: start was earlier (SUPERSEDE)", act
            continue
        verb = (33 if phase == SUSPEND else 32) + (64 if told else 0)
        shape = {BEGIN: Phase.BEGIN, END: Phase.END, DISPOSITION: Phase.END}.get(phase, Phase.INSTANT)
        if m["inst"]:
            data["key"] = f"s{m['inst']}"  # the device's key for this stretch
        label = "confirmed" if cites else "told" if told else "punched"
        act = Act(
            "act", owner, DEVICE, verb=verb, phase=shape, cites=cites,
            stratum=Stratum.REPORTED if told else Stratum.ENACTED,
            roles={**roles, **({"src": "owner"} if told else {})}, data=data)
        if phase in (BEGIN, END, DISPOSITION):
            punched[(m["inst"], "S" if phase == BEGIN else "E")] = act_digest(act)
        yield m["seq"], f"{label} {kind} position {verb} {shape.name.lower()}", act


def main():
    text = open(sys.argv[2]).read() if len(sys.argv) > 2 else read_device()
    marks = parse(text)
    if not any(m["phase"] == SESSION and m["cite"] == 15 for m in marks):
        sys.exit("the opening is not complete on this log")
    kernel, refused = CategoryKernel(), 0  # define_kind needs the category layer
    for seq, what, act in acts(marks):
        verdict = kernel.apply(act)
        if not verdict.accepted:
            refused += 1
        print(f"  mark {seq:3}  {'accepted' if verdict.accepted else f'REFUSED {verdict.code}'}  {what}")
    print(f"history digest {kernel.history_digest()}")
    print(f"effect digest  {kernel.effect_digest()}")
    print(f"refused: {refused}")


if __name__ == "__main__":
    main()
