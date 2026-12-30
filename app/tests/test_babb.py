import sys, tempfile
sys.path.insert(0,"/home/hatch/workspace/babb-pi-app")
from babb_pi.store import Store
def test_fold_verify():
    with tempfile.TemporaryDirectory() as d:
        s=Store(d); s.append("money",{"dir":"in","amount":120}); s.append("money",{"dir":"out","amount":45}); s.append("count",{"unit":"boxes","n":17})
        assert s.verify(); f=s.fold(); assert f["got"]==120 and f["paid"]==45 and f["counts"]["boxes"]==17
