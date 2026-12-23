"""Run against a server with all ten model 33 tables prepared."""
import json
from urllib.request import Request,urlopen
from urllib.error import HTTPError
from server import replay
BASE="http://127.0.0.1:8080/api/"
def api(route,data=None,code=200):
    req=Request(BASE+route,headers={'Content-Type':'application/json'},
                data=None if data is None else json.dumps(data).encode())
    try:
        with urlopen(req,timeout=420) as r:
            assert code==r.status
            return json.load(r)
    except HTTPError as e:
        if e.code!=code: raise RuntimeError(e.read().decode()) from e
        return json.load(e)

def main():
    cfg=api("config")
    assert cfg["recommended"]["strategy"]=="early33"
    assert api("prepare",{"profile":"relative"})["ready"]
    b=list(range(25));b[23],b[24]=b[24],b[23]
    for change in [dict(seconds=10),dict(nodes=1000),dict(strategy="warm2"),dict(profile="component",strategy="early33")]:
        assert "error" in api("solve",dict({"board":b,"profile":"relative"},**change),400)
    api("cache/release",{})
    cases=api("cases/deepcubea496")
    for i,board in enumerate([b,cases[142]["board"],list(range(25))]):
        r=api("solve",{"board":board})
        assert r["strategy"]=="early33" and r["pdb_cache_hit"]==(i>0)
        assert r["found"] and len(r["path"])==r["length"] and replay(board,r["path"])
        assert r["progress"]["groups_done"]==r["progress"]["groups_total"]==10
        assert r["optimal"]==(r["length"]==r["lower"])
        if i!=1:assert r["optimal"] and r["length"]==(1 if i==0 else 0)
        else:assert r["lower"]<=cases[142]["optimal"]<=r["length"]
        print(i,r["length"],r["lower"],r["seconds"],r["wall_seconds"],r["pdb_cache_hit"],flush=True)
    assert api("cache/release",{})["pdb_cache"]["state"]=="empty"
    print("PASS early33")
if __name__=="__main__":main()
