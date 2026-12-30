import json, hashlib, os, time
from pathlib import Path
def home(): return Path(os.environ.get("BABB_PI_HOME", Path.home()/".babb-pi"))
class Store:
    def __init__(self, root=None): self.root=Path(root) if root else home(); self.root.mkdir(parents=True,exist_ok=True); self.log=self.root/"marks.jsonl"
    def marks(self):
        if not self.log.exists(): return []
        return [json.loads(x) for x in self.log.read_text().splitlines() if x.strip()]
    def append(self, kind, data, stratum="enacted"):
        ms=self.marks(); prev=ms[-1]["hash"] if ms else "GENESIS"
        m={"n":len(ms)+1,"kind":kind,"data":data,"stratum":stratum,"entered":int(time.time()),"prev":prev}
        m["hash"]=hashlib.sha256(json.dumps(m,sort_keys=True).encode()).hexdigest()[:16]
        with self.log.open("a") as f: f.write(json.dumps(m,sort_keys=True)+"\n")
        return m
    def verify(self):
        prev="GENESIS"
        for m in self.marks():
            if m["prev"]!=prev: return False
            h=m.pop("hash"); calc=hashlib.sha256(json.dumps(m,sort_keys=True).encode()).hexdigest()[:16]; m["hash"]=h
            if calc!=h: return False
            prev=h
        return True
    def fold(self):
        got=paid=owe=0; counts={}
        for m in self.marks():
            d=m["data"]
            if m["kind"]=="money":
                amt=d.get("amount",0)
                if d.get("dir")=="in": got+=amt
                elif d.get("dir")=="out": paid+=amt
                if d.get("pair")=="owe": owe+=amt
            if m["kind"]=="count": counts[d.get("unit","?")]=counts.get(d.get("unit","?"),0)+d.get("n",0)
        return {"got":got,"paid":paid,"owe":owe,"counts":counts,"marks":len(self.marks())}
