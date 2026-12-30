import argparse, json, glob
from .store import Store
from .server import serve
def main(argv=None):
    p=argparse.ArgumentParser(prog="babb-pi"); sub=p.add_subparsers(dest="cmd",required=True)
    sub.add_parser("status"); sub.add_parser("verify"); sub.add_parser("fold"); sub.add_parser("devices")
    s=sub.add_parser("serve"); s.add_argument("--port",type=int,default=8766)
    m=sub.add_parser("money"); m.add_argument("dir",choices=["in","out"]); m.add_argument("amount",type=float); m.add_argument("--pair",default="?")
    c=sub.add_parser("count"); c.add_argument("unit"); c.add_argument("n",type=int)
    t=sub.add_parser("task"); t.add_argument("text")
    n=sub.add_parser("note"); n.add_argument("text")
    a=p.parse_args(argv); st=Store()
    if a.cmd=="serve": serve(a.port); return
    if a.cmd=="devices": print(json.dumps({"serial":sorted(glob.glob("/dev/ttyACM*")+glob.glob("/dev/ttyUSB*")),"note":"probe STATUS before trust; foreign ports rejected"})); return
    if a.cmd=="money": print(json.dumps(st.append("money",{"dir":a.dir,"amount":a.amount,"pair":a.pair}))); return
    if a.cmd=="count": print(json.dumps(st.append("count",{"unit":a.unit,"n":a.n}))); return
    if a.cmd in ("task","note"): print(json.dumps(st.append(a.cmd,{"text":a.text},"planned" if a.cmd=="task" else "enacted"))); return
    if a.cmd=="verify": print(json.dumps({"ok":st.verify(),"marks":len(st.marks())})); return
    print(json.dumps(st.fold() if a.cmd=="fold" else {"home":str(st.root),**st.fold(),"verify":st.verify()}))
if __name__=="__main__": main()
