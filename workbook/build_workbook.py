#!/usr/bin/env python3
"""Regenerate Babb PI workbooks + CSV mirrors from canonical markdown + curated aspect tables.
Markdown in babbworks/babb-pi (staged ~/workspace/babb-pi-recording-install) stays canonical;
workbook is a derived, regenerable view. Run: python3 build_workbook.py"""
import csv, re, pathlib, hashlib
from openpyxl import Workbook
from openpyxl.styles import Font, PatternFill, Alignment
from openpyxl.utils import get_column_letter

ROOT = pathlib.Path.home()/"workspace/babb-pi-workbook"
STAGE = pathlib.Path.home()/"workspace/babb-pi-recording-install"
NEXT = pathlib.Path.home()/"workspace/babb-pi-next"

def parse_md_table(path):
    rows=[]
    for line in pathlib.Path(path).read_text().splitlines():
        if line.startswith("|") and "---" not in line:
            cells=[c.strip() for c in line.strip().strip("|").split("|")]
            rows.append(cells)
    return rows[1:] if rows else []  # drop header

def decisions():
    text=(STAGE/"docs/decisions.md").read_text()
    out=[]
    for m in re.finditer(r"### (D-\d+)(?: · ([\d-]+))? — (.+?)\n(.*?)(?=\n### |\n## |\Z)", text, re.S):
        body=" ".join(m.group(4).split())[:600]
        date=m.group(2) or ("2026-12-29" if int(m.group(1)[2:])>=16 else "")
        status="staged-unpushed" if m.group(1)=="D-32" else ("landed 2bc6418" if int(m.group(1)[2:])>=18 else "landed")
        out.append([m.group(1),date,m.group(3).strip(),status,body,"docs/decisions.md"])
    return out

def gs2():
    rows=parse_md_table(STAGE/"registers/gen-spec-2-adjustments.md")
    out=[[r[0],r[1],r[2],r[3],r[4],"open"] for r in rows if r and r[0].startswith("GS2")]
    extra="""GS2-021|AMB|Class representation kind vs facet at capture|Probe 2026-12-29|Profile
GS2-022|EXT|Provided-span accounting excess/unused|Probe|Method/books opt-in D-21
GS2-023|EXT|Lap/switch atomic pair semantics|Probe|Coordinator GS2-030
GS2-024|AMB|Pause/break/waiting vocabulary|Probe/investigation|Profile primaries D-19
GS2-025|EXT|Profile synonym sets for begin/end|Probe|Profile
GS2-026|AMB|Device-enacted auto-end authority|Probe|Grant/profile
GS2-027|AMB|Handover/on-call allocation|Probe|Method registry
GS2-028|AMB|Interruption coverage guidance suspension/phase/pending/gap|Investigation|Profile mapping
GS2-029|EXT|Projected assembly + enacted citation; abandoned disposition|D-24|Profile/extension
GS2-030|EXT|Coordinator contract single-writer/latch/atomic/stub-first|D-32|Device-port law candidate
GS2-031|AMB|PAUSE encoding SUSPEND/RESUME vs end+begin (D-25 suspend)|Investigation|Profile
GS2-032|AMB|BREAK sanction claim at punch (D-27)|Investigation|Profile""".splitlines()
    out+=[[ *l.split("|"),"open"] for l in extra]
    return out

S={}  # sheet -> (headers, rows)
S["Decisions"]=(["ID","Date","Title","Status","Body excerpt","Source"],decisions())
for name,file in [("Findings","findings.md"),("Ideas","ideas.md"),("Observations","observations.md"),
                  ("Devices","devices.md"),("Releases","releases.md"),("Experiments","experiments.md")]:
    rows=parse_md_table(STAGE/"registers"/file)
    hdr={"Findings":["ID","Finding","Status"],"Ideas":["ID","Date","Claim","Idea"],
         "Observations":["ID","Date","Claim","Observation"],"Devices":["ID","Device","State"],
         "Releases":["ID","Date","Bundle"],"Experiments":["ID","Experiment","State"]}[name]
    S[name]=(hdr,rows)
S["GS2_Adjustments"]=(["ID","Class","Potential adjustment","Uncovered by","Proposed home","Status"],gs2())
S["Issues"]=(["Issue","Lane","Title","Register refs","Status","Done means"],[
 [1,"device-tqt/host","Reproducible build from fresh clone","FND-001","open; paused by owner doubt; vendor delta cleared Setup211","Pin mechanism+claim chosen; fresh clone builds; flash-and-look OBS/REL"],
 [2,"core/journal","Extract core/journal/device-port seams behind characterization tests","FND-002,FND-010","open; C99 core started babb-pi-next","Preview behaviour frozen by tests; seams extracted"],
 [3,"journal/clock","Single source of truth totals always replay","FND-003","open; core fold does this","No saved-state blob authority"],
 [4,"journal","Named recovery states + versioning/migration","FND-004","open","No undifferentiated LOG ERROR; migration designed"],
 [5,"journal","Measure capacity; full/export-archive flow","FND-005","open","Transitions capacity measured; designed full flow"],
 [6,"clock","Occurrence vs commit; monotonic 64-bit + boot identity","FND-006,IDEA-002","open; core has ticks","Edge latch in firmware; anchors"],
 [7,"clock/core","Sessions/days totals","FND-007","open; D-28 decided","Declared session/day; today answerable"],
 [8,"core","Grants scoped to exactly what Babb needs","FND-008","open; D-20/D-30","Minimal grants; model reported/projected"],
 [9,"docs","Reconcile MAP/decisions/read order","FND-009","partly landed","Sweep complete"],
 [10,"clock","On-device record format decision","IDEA-001","DEFERRED by owner; do not re-raise unasked","Owner chooses binary+JSONL / JSON / binary+mirror"]])
S["Primaries"]=(["Class","Intention","Clock","Notes","Decision"],[
 ["WORK","Doing","runs","Start simpler sense; lap=new instance","D-19"],["LEARN","Learning/apprenticeship","runs","Mixes with work or alone","D-18/D-19"],
 ["TEACH","Teaching/instructing","runs","First-class","D-19"],["RELATED","Connected span nested or goal-related","runs","Counts toward work, method declares","D-22"],
 ["PAUSE","Unwelcome deviation, return ASAP","suspend holding or consuming","Instance lives through; new instance allowed","D-25"],
 ["REST","Rest/recharge, limitation not preference","stopped for work measure","Regular or BREAK selection; span optional","D-27"],
 ["BREAK","REST + sanctioned provided span","as REST","Sanction claimed at punch; excess/unused by method","D-21/D-27"],
 ["WAIT","Condition not act (facet/pending)","varies","No WAIT verb; reason facet","Investigation"]])
S["Gestures"]=(["Gesture","Action","Notes"],[
 ["Left single","WORK begin / lap","Begin-while-running same class = lap instance"],["Left double","LEARN",""],["Left hold","TEACH",""],
 ["Right single","PAUSE / resume","Suspension D-25"],["Right double","RELATED nest",""],["Right hold","REST selection regular/BREAK","Span by grid after"],
 ["Both single","Home / grid","Customer numbers job letters"],["Both hold","Session end / lock (proposed)","D-23/D-28"]])
seq=parse_md_table(NEXT/"docs/01-sequencer-designer-spec.md")
S["Sequencer_Params"]=(["Parameter","Range","Default","Who may change","Breaks at extreme"],seq)
S["Coordinator_Lanes"]=(["Priority","Lane","Proposers","Bound default","Rule"],[
 [1,"boundary","human punches",8,"Pre-empts queued, never mid-batch"],[2,"disposition","reflect, batch accept",8,""],
 [3,"anchor","USB time tie",4,""],[4,"assembly/facet","preparation, tray",16,"Queued facets keep tray precedence"],
 [5,"model","borrowed model proposals","16, 6/min","Grant-gated D-30"],[6,"sync/heartbeat","second Babb, liveness",4,"Yields always"]])
S["Tray_Rules"]=(["Rule","Detail","Source"],[
 ["Tray is UI state not write cache","Facets write immediately citing punch; power death loses only unmade selections","02-tray-design"],
 ["Close events","Next punch / screen sleep / home / session end","D-29"],["Precedence","Tray facet completes punch; later = reflect assertion, later facet supersedes class","D-18"],
 ["REST/BREAK span","Tray facet after selection","D-27"],["Model pre-fill","Proposal only, human confirms","D-30"]])
S["Mechanisms_Queue"]=(["#","Mechanism","Layer","Status","Gated by","Evidence owed"],[
 [1,"Coordinator/sequencer","foundation","core coded, tests pass","—","crash/flood/overflow probes"],
 [2,"Core/journal/port seams","foundation","C99 core started","characterization tests","host tests"],
 [3,"Record format","foundation","DEFERRED owner","owner return","capacity measurement"],
 [4,"Recovery states/versioning","foundation","designed direction","record format","migration vectors"],
 [5,"Capacity/export-archive","foundation","unmeasured","record format","measurement OBS"],
 [6,"Reproducible build","foundation","recommendation ready","owner pin choice","fresh-clone build+flash"],
 [7,"Six primaries+mapping B","clock","core coded","port","device OBS"],
 [8,"Suspension pause+dispositions","clock","core coded","port UI","device OBS"],
 [9,"Occurrence/monotonic/anchors","clock","core ticks","port latch, USB anchor","drift measurement"],
 [10,"Session/day today framing","clock","decided D-28","port display","device OBS"],
 [11,"Assembly+tray","clock","core+design","port UI","device OBS"],
 [12,"Grid selection","clock","designed direction","port UI","usability OBS"],
 [13,"Method registry/folds","clock","core fold partial","—","method vectors"],
 [14,"Scoped grants/model confirm","trust","decided D-20/D-30","identity","negative vectors"],
 [15,"Root+child boards/genesis","trust","decided D-17","kernel/profile","genesis evidence"],
 [16,"Designer tool","trust","lean spec","mechanisms built","parameter proof"],
 [17,"Host tools export/verify","trust","preview scripts","record format","replay verify"],
 [18,"Conformance vectors","trust","gated claims D-31","kernel","denominators"]])
S["Architecture"]=(["Layer","Contents","Seam","Standing"],[
 ["STREAM gen-spec-2","inherited law 128/monoid, phase, strata, grants, books, anchors","profile/bridge, declared break only","adopted 2026-12-18"],
 ["Babb profile","primaries, kinds, methods, day boundary, gesture map","babb-pi own codebase","decisions D-16..D-32"],
 ["babb-core C99","coordinator, marks, suspension, folds; no heap/Arduino","storage+port interfaces","started, 20 checks pass"],
 ["babb-journal","append-only versioned records, replay, integrity, capacity","storage interface","format deferred"],
 ["Device port T-QT","ESP32-S3 display/buttons/flash/USB/monotonic/RNG","thin port","preview exists, next port owed"],
 ["Reader/lenses","master-lens machine folds Views","declared fold only","exploration"],
 ["Genero/engines","borrowed model, channels","reported/projected grant","decided shape D-30"],
 ["Designer/API","manipulation points+edges, profiles as configuration","CLI/tools","lean spec D-32"]])
S["Kinds_Facets"]=(["Item","Kind or facet","Rule"],[
 ["Primary class","kind at punch","Claimed at punch D-18; undeclared kind refuses KIND-01/02"],
 ["Reclassification","facet assertion","Later facet supersedes for folds; punch stands"],
 ["Association customer/job","facet","Small identifiers grid search; purest punching first"],
 ["Reason/place/crew/tool","facet",""],["Provided span/sanction","facet","BREAK D-27"],["Instruction mode","facet",""],
 ["Synonym vocabulary","profile","Begin/end synonym sets GS2-025"],["WAIT reason","facet/pending","Condition not act"]])
S["Methods_Folds"]=(["Method","Definition","Declared by"],[
 ["run","sum interval durations","method registry"],["actor","union per actor"],["wall","union coverage"],
 ["peak","max concurrency"],["work-incl-related","work+related nested+goal D-22"],["excess/unused","provided span vs actual D-21"],
 ["today/session","declared window fold D-28"],["allocation","equal/priority declared, sums to wall"],
 ["disposition checksum","begins=intervals+open+excluded; orphans separate"]])
S["Strata"]=(["Stratum","Meaning","Who writes","Promotion"],[
 ["enacted/punched","actually happened","human punch","—"],["reported","claimed after, labelled","human/model proposal","human confirmation"],
 ["projected/planned","assembly/plan","human/model","enacted punch citing it; never auto-promotes"]])
S["Grants"]=(["Principal","May write","Scope rule","Decision"],[
 ["human root","enacted","default grants don't distinguish class","D-20"],["device","boundary under template","class scope allowed","D-20"],
 ["borrowed model","reported/projected only","batch general accept + one-click inspect","D-30"],
 ["other Babb","contact/reconcile","child board narrow grant, severable","D-17"]])
S["Boards"]=(["Board","Role","Grant/severance"],[
 ["root Babb","person-bound world genesis","root authority"],["child per device","T-QT first","lost device=close one child"],
 ["child per concern","when earned","narrow grants"],["staging root","genesis rehearsal","exactly one T-QT child first"]])
S["Time_Coordinates"]=(["Coordinate","Meaning","Rule"],[
 ["sequence","log order","coordinator assigns"],["monotonic tick","uint64 ms boot-relative","duration=end-begin same boot"],
 ["boot identity","power epoch","incomparable across boots without anchor"],["occurrence","stable edge latch","fold uses occurrence"],
 ["commit","classifier/write time","audit delta evidence"],["wall anchor","monotonic↔wall source+uncertainty","only anchors move authority time"],
 ["evaluation/window","fold instant/window","declared fold"],["tiers T0-T3","monotonic/wall-est/RTC/disciplined","IDEA-002 proposed"]])
S["Session_Day"]=(["Element","Rule","Status"],[
 ["session","declared open/close, proposed first punch","D-28"],["day boundary","declared profile, midnight default","D-28"],
 ["today framing","date/time display, visual confirmation today","start here"],["backdated","reported UI, spans right away, no running punch","flagged not coding yet"],
 ["future","planning projected UI","flagged"],["day/month lists","entry selection","flagged enrichment"]])
S["UI_Surfaces"]=(["Surface","Shows/does","Status"],[
 ["home","Babb character, date/time, today frame","preview+next"],["clock card","running instance(s), held suspended","next"],
 ["REST selection","regular vs BREAK, span grid","D-27"],["grid","customer numbers/job letters search","designed"],
 ["reflect","dispositions, reclassify, batch accept+inspect","decided"],["assembly","pre-stage projected entry","D-24"],
 ["tray","facet completion until close event","D-29"],["Bonjour","both-buttons screen preview","preview"]])
S["Designer_Points"]=(["Mechanism","Manipulation points","Adjustable by"],[
 ["sequencer","lane order/bounds/rate/stub/atomicity/overflow/latch/heartbeat","profile/owner/nobody per spec"],
 ["tray","close events, precedence","profile"],["gestures","mapping B assignments","profile"],
 ["primaries","class set promotion WAIT/TRAVEL/CARE","owner/profile"],["day boundary","boundary instant","profile"],
 ["grants","class scope, model rate, auto-accept","owner"],["methods","fold definitions","method registry"],
 ["record format","binary/JSON/mirror","owner deferred"]])
S["Designer_Edges"]=(["Edge","Relationship","Risk if unmapped"],[
 ["sequencer↔tray","queued facets keep precedence","facet kind changes silently"],["sequencer↔flash","stub×punches=wear","capacity surprise"],
 ["gestures↔occurrence","classifier latency vs latch","boundary lies"],["grants↔model lane","rate/spam","assembly spam"],
 ["assembly↔boundary","punch never blocked by assembly","preparation traps punch"],["day↔methods","today window","totals shift"],
 ["boards↔grants","child severance","lost device authority"],["strata↔confirmation","batch accept cites batch","hidden enactment"]])
S["Conformance"]=(["Claim","Allowed when","Current standing"],[
 ["preview working clock/home","owner OBS-001","true, labelled preview"],["reference-JSON journal","stated as such","not standardized wire format"],
 ["STREAM-based","vectors pass denominators","not yet"],["full gen-spec-2 conformance","suite pass","not claimed D-31"]])
S["Risks"]=(["Risk","Impact","Mitigation"],[
 ["flash wear stub-first","capacity/life","tiny stub, measure #5"],["single coordinator SPOF","all writes","bounded simple loop, probes"],
 ["model assembly spam","log pollution","rate limit grant"],["pocket presses","false punches","void disposition, lock"],
 ["battery death mid-span","interrupted","typed gap never invent"],["grant hardening placeholders","authority","scoped grants #8"],
 ["designer knobs before machinery","wrong map","lean spec, grow per mechanism"]])
S["Unknowns"]=(["Unknown","How resolved","Blocks"],[
 ["exact T-QT variant/battery","inspect/record DEV","pocketable"],["journal identity/genesis date","first export","identity"],
 ["NVS/flash capacity transitions","measure #5","record format"],["awake/sleep drift","measure anchors","time quality"],
 ["sleep/wake latency, pocket press","device OBS","power design"],["watch crystal presence","board verify; do not assert","sleep accuracy"]])
S["Dependencies"]=(["Item","Depends on","Type"],[
 ["journal internals","record format","owner decision"],["capacity","record format+stub","measurement"],
 ["port UI","core+gesture map","build"],["conformance claims","vectors","evidence"],["GS2 graduation","STREAM issue+vectors+owner","standard"],
 ["designer tool","mechanisms built","proof"]])
S["Profiles"]=(["Profile","Shape","Status"],[
 ["personal pocket","mapping B, today frame, shown excess","next iteration"],["crew/apprenticeship","books posting opt-in, TEACH/LEARN","D-21"],
 ["industrial","assembly required-where-prepared option, synonym sets","profile option"],["spaceflight","declared day/sol, strict grants","anticipated"],
 ["factory/clinic","general mechanisms graduate to STREAM","GS2 register"]])
S["Pillars_Character"]=(["Element","Statement","Standing"],[
 ["pillar 1","Presence/continuity is soul","owner-confirmed"],["pillar 2","Scarcity is personality","owner-confirmed"],
 ["pillar 3","Many Babbs reconcile","owner-confirmed"],["pillar 4","Keeper of working life","owner-confirmed"],
 ["pillar 5","Brain user can open/rewrite (designer)","owner-confirmed"],["character","white round head, slit eyes, arrow smile; green Hi variant; SVG","images confirmed 2026-12-29"],
 ["conception","continuity borrows model, serves without","D-05"],["primitives spine","tasks notes time resources","D-03"]])
S["Lenses"]=(["Lens","Contribution","Standing"],[
 ["Burroughs","ordered tape/sequence","proposal"],["Bundy","punch intervals duration","draft method+lab, foundational"],
 ["Board","now/liveness open punches","proposal"],["Frick","state transitions","attribution unverified"],
 ["Hollerith","time-by-object matrix","proposal"],["Pacioli","books signed quantities; ledger core kernel","gen-spec-2 law"],
 ["Felt","density/rate","proposal"],["Dey","behavioural texture fragmentation","proposal"],
 ["Cooper","day shape polar","attribution unverified"],["Sessions","inferred grouping lens only","proposal"],
 ["Baldwin","recursive deltas","upstream"],["Grant","derived metrics 2nd differences","upstream"],
 ["Erlang","waiting vs working queues","proposed"],["Gantt","plan vs actual","proposed"],
 ["Shewhart","variation governor","proposed"],["Regeneration","adaptive flywheel","constructs unqualified"]])
S["Punch_Variants"]=(["Variant","Reduction"],[[v,"Mark/Coordinate/Fold"] for v in
 "begin,end,lap-same,lap-switch,lap-nest,pause-stopped,pause-running,wait,break-noted,break-stopped,break-provided,related-nested,related-goal,report,plan,correct-split,correct-merge,correct-void,heartbeat,suspend,interrupted,handover,on-call,travel,session-boundary,retroactive-lap,pocket-press-void".split(",")])
S["Tests_Evidence"]=(["Evidence","Result","Limits"],[
 ["probe concurrency/classification","16/16 pass","lab, no final treatment"],["C99 core make test","20 checks 0 failures","host only, no port"],
 ["preview device","OBS-001 working well","simple beginning"],["conformance suite","not run","no claim"]])
S["Sources_Methodology"]=(["Source","Methodology lesson","Used how"],[
 ["STREAM reference pack","compile existing docs, FREEZE+MANIFEST.sha256, index only, regenerate per version","pack structure"],
 ["signature-census-128.csv","one row per position, coordinate bits, evidence column","aspect sheets one row per element"],
 ["declared-breaks.csv","id, old, new, reason, status","GS2/decisions status discipline"],
 ["statements-additions.csv","statement, marker, source","claim labels"],
 ["tracking handoffs","lane/status/done rows","issues sheet"],
 ["babb-home checkout","website copies, not project furnishing template; standard lives in stream repo","not used as template; noted gap"],
 ["babb-pi recording system","issues=work, registers=evidence, decisions=owner, inbox=capture","canonical sources"]])
S["Glossary"]=(["Term","Meaning"],[
 ["Mark","boundary act identity phase stratum kind"],["Coordinate","tick boot anchors quality"],
 ["Declared Fold","answer=fold(prefix,method,window,evaluation)"],["assembly","entry prepared before boundary, projected"],
 ["tray","post-punch facet completion window"],["stub","tiny first write seq+tick+boot+checksum"],
 ["typed gap","named unknown, never invented time"],["profile","declared configuration narrowing law"]])

def write_book(path, sheets):
    wb=Workbook(); wb.remove(wb.active)
    fill=PatternFill("solid",fgColor="1F3864"); font=Font(bold=True,color="FFFFFF")
    for name,(hdr,rows) in sheets.items():
        ws=wb.create_sheet(name[:31])
        ws.append(hdr)
        for c in ws[1]: c.fill=fill; c.font=font
        for r in rows: ws.append([str(x) for x in r])
        ws.freeze_panes="A2"; ws.auto_filter.ref=ws.dimensions
        for i,h in enumerate(hdr,1):
            w=max([len(str(h))]+[min(len(str(r[i-1])),60) for r in rows if len(r)>=i])
            ws.column_dimensions[get_column_letter(i)].width=min(max(w+2,12),62)
        for row in ws.iter_rows(min_row=2):
            for c in row: c.alignment=Alignment(wrap_text=True,vertical="top")
    wb.save(path)

def main():
    (ROOT/"csv").mkdir(parents=True,exist_ok=True)
    index=[["Sheet","Rows","Purpose"]]+[[k,len(v[1]),"aspect table"] for k,v in S.items()]
    master={"README_INDEX":(index[0],index[1:]),**S}
    write_book(ROOT/"BABB-PI-MASTER.xlsx",master)
    designer={k:S[k] for k in ["Sequencer_Params","Coordinator_Lanes","Designer_Points","Designer_Edges","Mechanisms_Queue","Architecture","Profiles","Dependencies"]}
    write_book(ROOT/"BABB-PI-DESIGNER-API.xlsx",designer)
    for name,(hdr,rows) in master.items():
        with open(ROOT/"csv"/f"{name}.csv","w",newline="") as f:
            w=csv.writer(f); w.writerow(hdr); w.writerows(rows)
    lines=["# MANIFEST — Babb PI workbook pack","Generated by build_workbook.py; markdown canonical, workbook derived.",""]
    for p in sorted(ROOT.rglob("*")):
        if p.is_file() and p.name!="MANIFEST.md":
            lines.append(f"{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.relative_to(ROOT)}  {p.stat().st_size}B")
    lines+=["",f"Sheets master: {len(master)}; designer: {len(designer)}; total data rows: {sum(len(v[1]) for v in S.values())}"]
    (ROOT/"MANIFEST.md").write_text("\n".join(lines)+"\n")
    print(f"master sheets={len(master)} designer sheets={len(designer)} rows={sum(len(v[1]) for v in S.values())}")
    for k,v in S.items(): print(k,len(v[1]))

if __name__=="__main__": main()
