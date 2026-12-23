#!/usr/bin/env python3
"""Local/LAN HTTP UI for the native C++ solver. Python standard library only."""
import argparse
from ipaddress import IPv4Address, IPv4Network
import json
import math
import os
from pathlib import Path
import subprocess
import tempfile
from collections import deque
import threading
import time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlsplit
from catalog import catalog, recommend
from resident import ResidentSolver

ROOT = Path(__file__).resolve().parents[1]
GROUPS = {
    "55554": ["0_1_2_5_6","3_4_8_9_14","7_10_11_12_15","13_17_18_19_23","16_20_21_22"],
    "6666": ["0_1_2_5_6_7","3_4_8_9_13_14","10_11_15_16_20_21","12_17_18_19_22_23"],
    "6666b": ["0_1_5_6_10_11","2_3_4_7_8_9","12_13_14_17_18_19","15_16_20_21_22_23"],
}
PATCHES=(12,17,18,19,22,23)
PROFILES = {
    "relative": ("6666 + 빈칸 보정표 6개", ["6666"], ["--zero-aware"]),
    "light": ("Linear Conflict", [], []),
    "balanced": ("55554 PDB", ["55554"], ["--packed-pdb"]),
    "six": ("6666 PDB", ["6666"], ["--packed-pdb"]),
    "component": ("6666 Component Zero + Lazy", ["6666"], ["--packed-pdb","--zero-aware","--component-zero","--lazy-partitions"]),
    "zero": ("6666 Zero-Aware Direct + Lazy", ["6666"], ["--packed-pdb","--zero-aware","--zero-direct","--lazy-partitions"]),
    "dual": ("6666 + 6666b Zero-Aware Block", ["6666","6666b"], ["--packed-pdb","--zero-aware"]),
    "directdual": ("6666 + 6666b Zero-Aware Direct", ["6666","6666b"], ["--packed-pdb","--zero-aware","--zero-direct"]),
    "lazydual": ("6666 + 6666b Zero-Aware Lazy", ["6666","6666b"], ["--packed-pdb","--zero-aware","--lazy-partitions"]),
    "fastdual": ("6666 + 6666b Direct + Lazy", ["6666","6666b"], ["--packed-pdb","--zero-aware","--zero-direct","--lazy-partitions"]),
}
DATASETS = {"korf50":"korf50.txt", "deepcubea100":"deepcubea100.txt", "deepcubea496":"deepcubea496.txt", "own_uniform100":"own_uniform100.txt"}
PACKED_STRATEGIES = ("packed32","dense32","reclaim20","single20","warm2")
BEAM_STRATEGIES = ("beam","ranktie","rankglobal","rankv2","cutoff4","mix3")
LEGACY_STRATEGIES = ("adaptive","portfolio","stitch","perimeter","hybrid","fast","buckets","fastbuckets","lines","fastall","grouped","optimal","ida")
MAX_RECORDS = 32000000
def solve_command(profile,strategy,nodes,seconds,db):
    _,parts,flags=PROFILES[profile]
    if strategy in BEAM_STRATEGIES:
        if profile!="component" or nodes!=0:raise ValueError("Beam requires Component Zero and automatic width")
        return ["--root",str(db),"--seconds",str(seconds),"--mode",strategy]
    if strategy in PACKED_STRATEGIES:
        if profile!="component":raise ValueError("Packed research modes require Component Zero")
        if strategy=="warm2" and seconds<=2:raise ValueError("Warm2 requires search time greater than 2 seconds")
    elif nodes>8000000:raise ValueError("Legacy modes support at most 8M records")
    args=["solve","--root",str(db),"--seconds",str(seconds),"--nodes",str(nodes),*flags]
    if parts:args+=["--pdb",",".join(parts)]
    if strategy in PACKED_STRATEGIES:
        args+=["--adaptive","--compact","--portfolio","--fast-state","--bucket-lower","--fast-lines","--grouped-open","--reserve-records","--packed-records","--branch-stats"]
        if strategy!="packed32":args+=["--packed-index","2"]
        if strategy in ("reclaim20","single20","warm2"):args+=["--packed-reclaim-percent","20"]
        if strategy in ("single20","warm2"):args.append("--packed-reclaim-single-pass")
        if strategy=="warm2":args+=["--post-weight","1.4","--post-weight-until","2"]
    elif strategy not in ("optimal","ida"):
        args+=["--adaptive","--compact"]
        if strategy!="adaptive":args.append("--portfolio")
        if strategy in ("stitch","hybrid"):args.append("--stitch")
        if strategy in ("perimeter","hybrid"):args+=["--perimeter","10"]
        if strategy in ("fast","fastbuckets","fastall","grouped"):args.append("--fast-state")
        if strategy in ("buckets","fastbuckets","fastall","grouped"):args.append("--bucket-lower")
        if strategy in ("lines","fastall","grouped"):args.append("--fast-lines")
        if strategy=="grouped":args.append("--grouped-open")
    elif strategy=="optimal":args+=["--weight","1"]
    else:args+=["--ida","--weight","1"]
    return args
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
    def __init__(self,solver,db,beam_solver=None,cache_seconds=600):
        self.solver=str(solver.resolve())
        sibling=solver.with_name("puzzle24_beam"+solver.suffix)
        self.beam_solver=str((beam_solver or sibling).resolve()) if (beam_solver or sibling).is_file() else None
        self.db=db.resolve()
        self.busy=threading.Lock()
        self.status={"state":"idle","phase":"idle","step":"","detail":"","metrics":{},"timings":{}}
        self.status_lock=threading.Lock()
        self.started=self.phase_started=self.step_started=time.monotonic()
        relative=solver.with_name("puzzle24_relative"+solver.suffix)
        self.relative_solver=str(relative.resolve()) if relative.is_file() else None
        self.benchmarks=catalog(beam_available=bool(self.beam_solver),relative_available=bool(self.relative_solver))
        self.recommended=recommend(self.benchmarks)
        self.worker=ResidentSolver(self.solver,ROOT,cache_seconds,self.read_progress)
    def start_status(self,state,phase,detail,total=0):
        now=time.monotonic()
        with self.status_lock:
            self.started=self.phase_started=self.step_started=now
            self.status={"state":state,"phase":phase,"step":"starting","detail":detail,
                         "metrics":{},"timings":{},"groups_done":0,"groups_total":total}
    def update_status(self,phase,step,detail="",metrics=None):
        now=time.monotonic()
        with self.status_lock:
            s=self.status
            if phase!=s["phase"]:
                s["timings"][s["phase"]]=s["timings"].get(s["phase"],0)+now-self.phase_started
                self.phase_started=self.step_started=now
                s["metrics"]={}
            if step!=s["step"] or (detail and detail!=s["detail"]):
                self.step_started=now
                if phase=="preparing":s["metrics"]={}
            s["phase"]=phase;s["step"]=step
            if detail:s["detail"]=detail
            if phase in ("searching","finalizing"):s["detail"]=""
            if metrics:s["metrics"].update(metrics)
            if phase=="loading" and step=="group_done":s["groups_done"]+=1
            if phase=="loading" and step=="cache_hit":
                s["groups_done"]=s["groups_total"];s["pdb_cache_hit"]=True
    def complete_group(self):
        with self.status_lock:self.status["groups_done"]+=1
    def finish_status(self,success):
        now=time.monotonic()
        with self.status_lock:
            s=self.status
            if s["state"] in ("preparing","solving"):
                s["timings"][s["phase"]]=s["timings"].get(s["phase"],0)+now-self.phase_started
                s["state"]="done" if success else "failed"
                s["elapsed"]=now-self.started
                s["phase_elapsed"]=now-self.phase_started
                s["step_elapsed"]=now-self.step_started
    def snapshot(self):
        now=time.monotonic()
        with self.status_lock:
            s=dict(self.status)
            s["metrics"]=dict(s["metrics"]);s["timings"]=dict(s["timings"])
            if s["state"] in ("preparing","solving"):
                s["elapsed"]=now-self.started;s["phase_elapsed"]=now-self.phase_started
                s["step_elapsed"]=now-self.step_started
                s["timings"][s["phase"]]=s["timings"].get(s["phase"],0)+s["phase_elapsed"]
            s["pdb_cache"]=self.worker.snapshot()
            return s
    def missing(self,profile):
        _,parts,flags=PROFILES[profile]
        zero="--zero-aware" in flags
        absent=[]
        for p in parts:
            for i,g in enumerate(GROUPS[p]):
                f=self.db/p/(g+".bin")
                if not (f.is_file() or Path(str(f)+".gz").is_file()) or (zero and not Path(str(f)+".zero.gz").is_file()):
                    absent.append((p,i,zero))
        if profile=="relative":
            if not self.relative_solver:raise ValueError("Build puzzle24_relative first")
            for z in PATCHES:
                f=self.db/f"patch{z}.bin"
                if not (f.is_file() and Path(str(f)+".zero.gz").is_file()):
                    absent.append(("patch",z,True))
        return absent
    def config(self):
        return {"profiles":[{"id":p,"label":v[0],"ready":not self.missing(p),"missing":len(self.missing(p))} for p,v in PROFILES.items() if p!="relative" or self.relative_solver],"status":self.snapshot(),"benchmarks":self.benchmarks,"recommended":self.recommended,"beam_available":bool(self.beam_solver),"max_records":MAX_RECORDS}
    def read_progress(self,line):
        try:
            _,phase,step,detail,*values=line.rstrip("\r\n").split("\t")
            metrics={k:int(v) for k,v in (item.split("=",1) for item in values)}
            self.update_status(phase,step,detail,metrics)
        except (ValueError,TypeError):
            pass
    def release_cache(self):
        if not self.busy.acquire(blocking=False):raise BlockingIOError("Solver is busy")
        try:
            self.worker.close()
            return {"pdb_cache":self.worker.snapshot()}
        finally:self.busy.release()
    def invoke(self,args,timeout,input=None,executable=None):
        # stdout is the stable CLI result protocol; stderr carries live progress.
        errors=deque(maxlen=20)
        with tempfile.TemporaryFile(mode="w+t",encoding="utf-8") as output:
            with subprocess.Popen([executable or self.solver,*args,"--progress"],cwd=ROOT,
                    stdin=subprocess.PIPE if input is not None else subprocess.DEVNULL,
                    stdout=output,stderr=subprocess.PIPE,text=True,encoding="utf-8",errors="replace") as p:
                def read_progress():
                    for line in p.stderr:
                        if not line.startswith("P24_PROGRESS\t"):
                            errors.append(line);continue
                        try:
                            _,phase,step,detail,*values=line.rstrip("\r\n").split("\t")
                            metrics={k:int(v) for k,v in (item.split("=",1) for item in values)}
                            self.update_status(phase,step,detail,metrics)
                        except (ValueError,TypeError):
                            errors.append(line)
                reader=threading.Thread(target=read_progress,daemon=True);reader.start()
                try:
                    if input is not None:
                        p.stdin.write(input);p.stdin.close()
                    p.wait(timeout=timeout)
                except BaseException:
                    p.kill();p.wait();raise
                finally:reader.join()
                output.seek(0);result=output.read()
                if p.returncode:raise RuntimeError(("".join(errors) or result or "Solver failed")[-1200:])
                return result
    def prepare(self,profile):
        if not self.busy.acquire(blocking=False): raise BlockingIOError("Solver is busy")
        success=False
        try:
            missing=self.missing(profile)
            if missing:self.worker.close()  # generation can change on-disk PDBs
            self.start_status("preparing","preparing",PROFILES[profile][0],len(missing))
            for i,(p,g,zero) in enumerate(missing,1):
                if p=="patch":
                    self.update_status("preparing","starting",f"patch {g}")
                    self.invoke(["patch",str(self.db),str(g)],1800,executable=self.relative_solver)
                    self.complete_group()
                    continue
                self.update_status("preparing","starting",f"{p} / {GROUPS[p][g]}")
                args=["generate","--root",str(self.db),"--pdb",p,"--group",str(g)]
                if zero:args+=["--zero-aware","--compact-generate"]
                self.invoke(args,1800)
                self.complete_group()
            if self.missing(profile):raise RuntimeError("PDB generation incomplete")
            success=True
            self.finish_status(True)
            return {"ready":True,"progress":self.snapshot()}
        finally:
            self.finish_status(success);self.busy.release()
    def solve(self,data):
        b=data.get("board")
        if not valid_board(b):raise ValueError("Board must be a solvable permutation of 0..24 (24 = blank)")
        profile=data.get("profile",self.recommended["profile"])
        if not isinstance(profile,str) or profile not in PROFILES:raise ValueError("Unknown profile")
        relative=profile=="relative"
        defaults=self.recommended if "profile" not in data else (
            {"strategy":"early33","nodes":0,"seconds":5} if relative else
            {"strategy":"adaptive","nodes":3000000,"seconds":10})
        seconds=data.get("seconds",defaults["seconds"])
        nodes=data.get("nodes",defaults["nodes"])
        strategy=data.get("strategy",defaults["strategy"])
        if type(seconds) not in (int,float) or not math.isfinite(seconds) or not 0.1<=seconds<=120:raise ValueError("Search time must be 0.1–120 seconds")
        if relative:
            if not self.relative_solver:raise ValueError("Build puzzle24_relative first")
            if strategy!="early33" or seconds!=5 or type(nodes) is not int or nodes!=0:
                raise ValueError("Early 33 requires 5 seconds and automatic width (nodes=0)")
            args=[str(self.db)]
        elif strategy not in LEGACY_STRATEGIES+PACKED_STRATEGIES+BEAM_STRATEGIES:raise ValueError("Unknown search strategy")
        elif strategy in BEAM_STRATEGIES:
            if not self.beam_solver:raise ValueError("Build puzzle24_beam first")
            if type(nodes) is not int or nodes!=0:raise ValueError("Beam uses automatic width (nodes=0)")
        elif type(nodes) is not int or not 1000<=nodes<=MAX_RECORDS:raise ValueError("Node limit must be 1,000–32,000,000")
        if not relative:args=solve_command(profile,strategy,nodes,seconds,self.db)
        if not self.busy.acquire(blocking=False):raise BlockingIOError("Solver is busy")
        success=False
        try:
            if self.missing(profile):raise ValueError("Generate the selected PDBs first")
            _,parts,flags=PROFILES[profile]
            self.start_status("solving","loading",PROFILES[profile][0],sum(len(GROUPS[p]) for p in parts)+(len(PATCHES) if relative else 0))
            begin=time.monotonic()
            board_input=" ".join(map(str,b))+"\n"
            executable=self.relative_solver if relative else self.solver
            if parts and self.worker.executable!=executable:
                self.worker.close()
                self.worker=ResidentSolver(executable,ROOT,self.worker.ttl,self.read_progress)
            if relative or self.worker.ttl>0 and parts:
                worker_args=["beam",*args] if strategy in BEAM_STRATEGIES else args
                raw=self.worker.run(worker_args,board_input,profile,seconds+(360 if relative else 180))
                if self.worker.ttl==0:self.worker.close()
            else:
                raw=self.invoke(args,seconds+180,board_input,self.beam_solver if strategy in BEAM_STRATEGIES else None)
            wall=time.monotonic()-begin
            lines=raw.splitlines()
            if not lines:raise RuntimeError("Empty solver output")
            r=dict(item.split("=",1) for item in lines[0].split())
            result={k:int(r[k]) for k in ("lower","length","expanded","peak_nodes")}
            result.update(found=r["found"]=="1",optimal=r["optimal"]=="1",seconds=float(r["seconds"]),wall_seconds=wall,profile=profile,strategy=strategy,path=lines[1] if len(lines)>1 else "")
            if result["found"] and (len(result["path"])!=result["length"] or not replay(b,result["path"])):raise RuntimeError("Solution replay failed")
            success=True
            self.finish_status(True)
            result["progress"]=self.snapshot()
            result["pdb_cache_hit"]=result["progress"].get("pdb_cache_hit",False)
            return result
        finally:
            if not success:self.worker.close()
            self.finish_status(success);self.busy.release()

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
        if path=="/api/status":return self.json(200,self.server.app.snapshot())
        if path.startswith("/api/cases/"):
            name=path.rsplit("/",1)[-1]
            if name not in DATASETS:return self.json(404,{"error":"Unknown dataset"})
            cases=[]
            for line in (ROOT/"benchmarks"/DATASETS[name]).read_text().splitlines():
                if not line or line.startswith("#"):continue
                i,d,*b=map(int,line.split());cases.append({"id":i,"optimal":d if d>=0 else None,"board":b})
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
            elif self.path=="/api/cache/release":result=self.server.app.release_cache()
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
    p.add_argument("--beam-solver",type=Path,default=None)
    p.add_argument("--pdb-cache-seconds",type=int,default=os.environ.get("PDB_CACHE_SECONDS","600"),help="Idle lifetime of one loaded PDB profile (0 disables)")
    a=p.parse_args()
    if not 0<=a.pdb_cache_seconds<=86400:p.error("PDB cache lifetime must be 0..86400 seconds")
    if not a.solver.is_file():p.error("Build the solver or pass --solver PATH")
    server=ThreadingHTTPServer((a.host,a.port),Handler);server.app=App(a.solver,a.db,a.beam_solver,a.pdb_cache_seconds)
    print(f"Puzzle24: http://localhost:{a.port}",flush=True)
    try:server.serve_forever()
    except KeyboardInterrupt:pass
    finally:
        server.server_close();server.app.worker.close()
if __name__=="__main__":main()
