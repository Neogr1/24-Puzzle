#!/usr/bin/env python3
"""Exercise a running local server and the real native solver."""
import json
import os
from http.client import HTTPConnection
import time
from urllib.request import urlopen, Request
from urllib.error import HTTPError
BASE="http://127.0.0.1:8080"
def get(path):
    with urlopen(BASE+path,timeout=10) as r:return r.read()
def post(path,data,code=200):
    req=Request(BASE+path,data=json.dumps(data).encode(),headers={"Content-Type":"application/json"})
    try:
        with urlopen(req,timeout=200) as r:
            assert r.status==code
            return json.load(r)
    except HTTPError as e:
        assert e.code==code,(e.code,e.read())
        return json.load(e)
def check_lan():
    board=list(range(25));board[-2],board[-1]=board[-1],board[-2]
    body=json.dumps(dict(board=board,profile="light",strategy="adaptive",seconds=2,nodes=300000))
    def request(address,host,path="/api/config",method="GET",origin=None,expected=200):
        conn=HTTPConnection(address,8080,timeout=30)
        headers={"Host":host}
        if origin is not None:headers["Origin"]=origin
        if method=="POST":headers["Content-Type"]="application/json"
        try:
            conn.request(method,path,body if method=="POST" else None,headers=headers)
            response=conn.getresponse()
            data=response.read()
            assert response.status==expected,(address,host,path,response.status,data)
            return data
        finally:conn.close()
    for host in ("localhost:8080","192.168.123.111:8080","10.0.0.2:8080","172.16.0.2:8080"):
        assert b"24 Puzzle" in request("127.0.0.1",host,"/")
        assert "profiles" in json.loads(request("127.0.0.1",host))
        result=json.loads(request("127.0.0.1",host,"/api/solve","POST","http://"+host))
        assert result["found"] and result["path"]=="R"
    for host in ("example.com:8080","8.8.8.8:8080","172.32.0.1:8080","192.168.1.1@localhost:8080"):
        request("127.0.0.1",host,expected=403)
    request("127.0.0.1","192.168.123.111:8080","/api/solve","POST","http://example.com",403)
    address=os.environ.get("PUZZLE24_LAN_TEST_IP")
    if address:
        host=address+":8080"
        assert b"24 Puzzle" in request(address,host,"/")
        assert "profiles" in json.loads(request(address,host))
        assert json.loads(request(address,host,"/api/solve","POST","http://"+host))["path"]=="R"
        print("PASS: HTTP and solve over non-loopback host IP",address)
    print("PASS: LAN Host headers and cross-origin rejection")

def main():
    for _ in range(60):
        try:config=json.loads(get("/api/config"));break
        except OSError:time.sleep(1)
    else:raise RuntimeError("Server did not start")
    assert b"24 Puzzle" in get("/") and b"buildFrames" in get("/app.js")
    assert len(json.loads(get("/api/cases/korf50")))==50
    assert len(json.loads(get("/api/cases/deepcubea100")))==100
    assert any(p["id"]=="light" and p["ready"] for p in config["profiles"])
    assert len(config["benchmarks"])>=21
    best=config["recommended"]
    expected=("relative","early33",0) if any(p["id"]=="relative" for p in config["profiles"]) else ("component","warm2",32000000)
    assert (best["profile"],best["strategy"],best["nodes"])==expected and best["seconds"]==5
    assert b'id="model-dialog"' in get("/") and b"collectModels" in get("/app.js") and b'id="benchmark-models"' not in get("/")
    # Fresh images intentionally ship no generated PDB. Generate once in the volume.
    prepared=post("/api/prepare",dict(profile="balanced"));assert prepared["ready"] and prepared["progress"]["state"]=="done"
    assert next(p for p in json.loads(get("/api/config"))["profiles"] if p["id"]=="balanced")["ready"]
    b=list(range(25));b[-2],b[-1]=b[-1],b[-2]
    for profile,strategy in [("light","adaptive"),("balanced","portfolio"),("balanced","hybrid"),("balanced","stitch"),("balanced","perimeter"),("balanced","fast"),("balanced","buckets"),("balanced","fastbuckets"),("balanced","lines"),("balanced","fastall"),("balanced","grouped"),("balanced","optimal"),("balanced","ida")]:
        r=post("/api/solve",dict(board=b,profile=profile,strategy=strategy,seconds=2,nodes=300000))
        assert r["found"] and r["optimal"] and r["length"]==1 and r["path"]=="R",r
        progress=r["progress"];assert progress["state"]=="done" and progress["phase"]=="finalizing"
        assert progress["groups_done"]==progress["groups_total"] and progress["metrics"]["incumbent"]==1
        assert "loading" in progress["timings"] and "searching" in progress["timings"] and "finalizing" in progress["timings"]
        assert json.loads(get("/api/status"))["state"]=="done"
    r=post("/api/solve",dict(board=list(range(25)),profile="light",seconds=1,nodes=1000))
    assert r["found"] and r["optimal"] and r["length"]==0 and r["path"]==""
    b[0],b[1]=b[1],b[0]
    assert "error" in post("/api/solve",dict(board=b),400)
    assert "error" in post("/api/prepare",dict(profile="unknown"),400)
    prepared=post("/api/prepare",dict(profile="balanced"));assert prepared["ready"] and prepared["progress"]["state"]=="done"
    check_lan()
    print("PASS: static UI, datasets, native search modes and benchmark catalog, parity, profile validation")
if __name__=="__main__":main()
