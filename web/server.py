#!/usr/bin/env python3
"""Local/LAN HTTP UI for the native C++ solver. Python standard library only."""
import argparse
from ipaddress import IPv4Address, IPv4Network
import json
import math
import os
from pathlib import Path
import subprocess
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit
from catalog import catalog, recommend

ROOT = Path(__file__).resolve().parents[1]
GROUPS = {
    "55554": ["0_1_2_5_6","3_4_8_9_14","7_10_11_12_15","13_17_18_19_23","16_20_21_22"],
    "6666": ["0_1_2_5_6_7","3_4_8_9_13_14","10_11_15_16_20_21","12_17_18_19_22_23"],
    "6666b": ["0_1_5_6_10_11","2_3_4_7_8_9","12_13_14_17_18_19","15_16_20_21_22_23"],
}
PROFILES = {
    "light": ("Linear Conflict", [], []),
    "balanced": ("55554 PDB", ["55554"], ["--packed-pdb"]),
    "six": ("6666 PDB", ["6666"], ["--packed-pdb"]),
    "zero": ("6666 Zero-Aware Direct + Lazy", ["6666"], ["--packed-pdb","--zero-aware","--zero-direct","--lazy-partitions"]),
    "dual": ("6666 + 6666b Zero-Aware Block", ["6666","6666b"], ["--packed-pdb","--zero-aware"]),
    "directdual": ("6666 + 6666b Zero-Aware Direct", ["6666","6666b"], ["--packed-pdb","--zero-aware","--zero-direct"]),
    "lazydual": ("6666 + 6666b Zero-Aware Lazy", ["6666","6666b"], ["--packed-pdb","--zero-aware","--lazy-partitions"]),
    "fastdual": ("6666 + 6666b Direct + Lazy", ["6666","6666b"], ["--packed-pdb","--zero-aware","--zero-direct","--lazy-partitions"]),
}
DATASETS = {"korf50":"korf50.txt", "deepcubea100":"deepcubea100.txt"}
GOAL = list(range(25))
LAN_NETWORKS = tuple(IPv4Network(n) for n in ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16"))

def valid_board(b):
    return (isinstance(b,list) and len(b)==25 and
            all(type(t) is int for t in b) and sorted(b)==GOAL and
            sum(a>c for i,a in enumerate(b) if a!=24 for c in b[i+1:] if c!=24)%2==0)

def replay(b,path):
    b=list(b);z=b.index(24)
    for m in path:
        p=z+{"L":-1,"R":1,"U":-5,"D":5}[m]
        if not 0<=p<25 or (m in "LR" and p//5!=z//5): return False
        b[z],b[p]=b[p],b[z];z=p
    return b==GOAL

class App:
    def __init__(self,solver,db):
        self.solver=str(solver.resolve())
        self.db=db.resolve()
        self.busy=threading.Lock()
        self.status={"state":"idle","message":""}
        self.benchmarks=catalog()
        self.recommended=recommend(self.benchmarks)
    def missing(self,profile):
        _,parts,flags=PROFILES[profile]
        zero="--zero-aware" in flags
        absent=[]
        for p in parts:
            for i,g in enumerate(GROUPS[p]):
                f=self.db/p/(g+".bin")
                if not (f.is_file() or Path(str(f)+".gz").is_file()) or (zero and not Path(str(f)+".zero.gz").is_file()):
                    absent.append((p,i,zero))
        return absent
    def config(self):
        return {"profiles":[{"id":p,"label":v[0],"ready":not self.missing(p),"missing":len(self.missing(p))} for p,v in PROFILES.items()],"status":self.status,"benchmarks":self.benchmarks,"recommended":self.recommended}
    def invoke(self,args,timeout,input=None):
        p=subprocess.run([self.solver,*args],cwd=ROOT,input=input,text=True,encoding="utf-8",capture_output=True,timeout=timeout)
        if p.returncode: raise RuntimeError((p.stderr or p.stdout or "Solver failed")[-1200:])
        return p.stdout
    def prepare(self,profile):
        if not self.busy.acquire(blocking=False): raise BlockingIOError("Solver is busy")
        try:
            missing=self.missing(profile)
            for i,(p,g,zero) in enumerate(missing,1):
                self.status={"state":"preparing","message":f"{p}: group {g+1} ({i}/{len(missing)})"}
                args=["generate","--root",str(self.db),"--pdb",p,"--group",str(g)]
                if zero:args.append("--zero-aware")
                self.invoke(args,1800)
            if self.missing(profile):raise RuntimeError("PDB generation incomplete")
            return {"ready":True}
        finally:
            self.status={"state":"idle","message":""};self.busy.release()
    def solve(self,data):
        b=data.get("board")
        if not valid_board(b):raise ValueError("Board must be a solvable permutation of 0..24 (24 = blank)")
        profile=data.get("profile",self.recommended["profile"])
        if not isinstance(profile,str) or profile not in PROFILES:raise ValueError("Unknown profile")
        seconds=data.get("seconds",10);nodes=data.get("nodes",self.recommended["nodes"] if "profile" not in data else 3000000)
        if type(seconds) not in (int,float) or not math.isfinite(seconds) or not 0.1<=seconds<=120:raise ValueError("Search time must be 0.1–120 seconds")
        if type(nodes) is not int or not 1000<=nodes<=5000000:raise ValueError("Node limit must be 1,000–5,000,000")
        strategy=data.get("strategy",self.recommended["strategy"] if "profile" not in data else "adaptive")
        if strategy not in ("adaptive","portfolio","stitch","perimeter","hybrid","fast","buckets","fastbuckets","lines","fastall","optimal","ida"):raise ValueError("Unknown search strategy")
        if not self.busy.acquire(blocking=False):raise BlockingIOError("Solver is busy")
        try:
            if self.missing(profile):raise ValueError("Generate the selected PDBs first")
            self.status={"state":"solving","message":PROFILES[profile][0]}
            _,parts,flags=PROFILES[profile]
            args=["solve","--root",str(self.db),"--seconds",str(seconds),"--nodes",str(nodes),*flags]
            if parts:args+=["--pdb",",".join(parts)]
            if strategy not in ("optimal","ida"):
                args+=["--adaptive","--compact"]
                if strategy!="adaptive":args.append("--portfolio")
                if strategy in ("stitch","hybrid"):args.append("--stitch")
                if strategy in ("perimeter","hybrid"):args+=["--perimeter","10"]
                if strategy in ("fast","fastbuckets","fastall"):args.append("--fast-state")
                if strategy in ("buckets","fastbuckets","fastall"):args.append("--bucket-lower")
                if strategy in ("lines","fastall"):args.append("--fast-lines")
            elif strategy=="optimal":args+=["--weight","1"]
            else:args+=["--ida","--weight","1"]
            begin=time.monotonic()
            raw=self.invoke(args,seconds+180," ".join(map(str,b))+"\n")
            wall=time.monotonic()-begin
            lines=raw.splitlines()
            if not lines:raise RuntimeError("Empty solver output")
            r=dict(item.split("=",1) for item in lines[0].split())
            result={k:int(r[k]) for k in ("lower","length","expanded","peak_nodes")}
            result.update(found=r["found"]=="1",optimal=r["optimal"]=="1",seconds=float(r["seconds"]),wall_seconds=wall,profile=profile,strategy=strategy,path=lines[1] if len(lines)>1 else "")
            if result["found"] and (len(result["path"])!=result["length"] or not replay(b,result["path"])):raise RuntimeError("Solution replay failed")
            return result
        finally:
            self.status={"state":"idle","message":""};self.busy.release()

class Handler(BaseHTTPRequestHandler):
    server_version="Puzzle24"
    def allowed_host(self):
        try:
            hosts=self.headers.get_all("Host",[])
            if len(hosts)!=1:return False
            raw=hosts[0]
            if not raw or any(c.isspace() for c in raw) or any(c in raw for c in "/\\?#@"):return False
            host=urlsplit("//"+raw)
            if host.port is not None and not 1<=host.port<=65535:return False
            if host.hostname in ("localhost","127.0.0.1","::1"):return True
            address=IPv4Address(host.hostname)
            return any(address in network for network in LAN_NETWORKS)
        except (ValueError,TypeError):return False
    def send_bytes(self,code,body,ctype):
        self.send_response(code);self.send_header("Content-Type",ctype);self.send_header("Content-Length",str(len(body)))
        self.send_header("Cache-Control","no-store");self.send_header("X-Content-Type-Options","nosniff")
        self.send_header("Content-Security-Policy","default-src 'self'; script-src 'self'; style-src 'self'; object-src 'none'; frame-ancestors 'none'; base-uri 'none'")
        self.end_headers()
        try:self.wfile.write(body)
        except (BrokenPipeError,ConnectionResetError):pass
    def json(self,code,data):
        self.send_bytes(code,json.dumps(data,ensure_ascii=False,allow_nan=False).encode(),"application/json; charset=utf-8")
    def do_GET(self):
        if not self.allowed_host():return self.json(403,{"error":"Localhost or private IPv4 address required"})
        path=urlsplit(self.path).path
        if path=="/api/config":return self.json(200,self.server.app.config())
        if path.startswith("/api/cases/"):
            name=path.rsplit("/",1)[-1]
            if name not in DATASETS:return self.json(404,{"error":"Unknown dataset"})
            cases=[]
            for line in (ROOT/"benchmarks"/DATASETS[name]).read_text().splitlines():
                if not line or line.startswith("#"):continue
                i,d,*b=map(int,line.split());cases.append({"id":i,"optimal":d,"board":b})
            return self.json(200,cases)
        files={"/":("index.html","text/html"),"/app.js":("app.js","text/javascript"),"/style.css":("style.css","text/css")}
        if path not in files:return self.json(404,{"error":"Not found"})
        f,ctype=files[path];self.send_bytes(200,(ROOT/"web"/"static"/f).read_bytes(),ctype+"; charset=utf-8")
    def do_POST(self):
        if not self.allowed_host():return self.json(403,{"error":"Localhost or private IPv4 address required"})
        origin=self.headers.get("Origin")
        if origin and origin!="http://"+self.headers.get("Host"):return self.json(403,{"error":"Cross-origin request denied"})
        try:
            if self.headers.get_content_type()!="application/json":raise ValueError("JSON required")
            n=int(self.headers.get("Content-Length","0"))
            if not 0<n<=8192:raise ValueError("Invalid request length")
            data=json.loads(self.rfile.read(n))
            if not isinstance(data,dict):raise ValueError("JSON object required")
            if self.path=="/api/solve":result=self.server.app.solve(data)
            elif self.path=="/api/prepare":
                p=data.get("profile")
                if not isinstance(p,str) or p not in PROFILES:raise ValueError("Unknown profile")
                result=self.server.app.prepare(p)
            else:return self.json(404,{"error":"Not found"})
            self.json(200,result)
        except (ValueError,KeyError,TypeError) as e:self.json(400,{"error":str(e)})
        except BlockingIOError as e:self.json(409,{"error":str(e)})
        except subprocess.TimeoutExpired:self.json(504,{"error":"Native process timed out"})
        except (RuntimeError,OSError) as e:self.json(500,{"error":str(e)})

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--host",default="127.0.0.1")
    p.add_argument("--port",type=int,default=8080)
    p.add_argument("--solver",type=Path,default=ROOT/"build"/("puzzle24.exe" if os.name=="nt" else "puzzle24"))
    p.add_argument("--db",type=Path,default=ROOT/"db")
    a=p.parse_args()
    if not a.solver.is_file():p.error("Build the solver or pass --solver PATH")
    server=ThreadingHTTPServer((a.host,a.port),Handler);server.app=App(a.solver,a.db)
    print(f"Puzzle24: http://localhost:{a.port}",flush=True)
    try:server.serve_forever()
    except KeyboardInterrupt:pass
    finally:server.server_close()
if __name__=="__main__":main()
