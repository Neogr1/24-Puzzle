"""Single idle-expiring native worker. The server serializes solve/prepare calls."""
import queue
import subprocess
import threading
import time
from collections import deque

class ResidentSolver:
    def __init__(self, executable, cwd, ttl, progress):
        self.executable=executable
        self.cwd=cwd
        self.ttl=ttl
        self.progress=progress
        self.lock=threading.RLock()
        self.proc=None
        self.reader=None
        self.lines=None
        self.timer=None
        self.state=("empty",None,None)
    def snapshot(self):
        state,profile,deadline=self.state
        return {"enabled":self.ttl>0,"ttl_seconds":self.ttl,"state":state,"profile":profile,
                "remaining_seconds":max(0,int(deadline-time.monotonic()+.999)) if deadline is not None else None}
    def _close(self):
        if self.timer:self.timer.cancel();self.timer=None
        p,self.proc=self.proc,None
        self.state=("empty",None,None)
        if p is not None:
            if p.poll() is None:
                p.kill()
            p.wait()
            if self.reader:self.reader.join()
            p.stdin.close();p.stdout.close()
        self.reader=None;self.lines=None
    def close(self):
        with self.lock:self._close()
    def _expire(self,deadline):
        with self.lock:
            if self.state[0]=="idle" and self.state[2]==deadline and time.monotonic()>=deadline:
                self._close()
    def _read(self,deadline):
        try:line=self.lines.get(timeout=max(0,deadline-time.monotonic()))
        except queue.Empty:raise subprocess.TimeoutExpired(self.executable,0) from None
        if line is None:raise RuntimeError("Native worker exited unexpectedly")
        return line.rstrip("\r\n")
    def _start(self,deadline):
        self.proc=subprocess.Popen([self.executable,"resident"],cwd=self.cwd,stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,encoding="utf-8",errors="replace",bufsize=1)
        p=self.proc;lines=self.lines=queue.Queue()
        def drain():
            try:
                for line in p.stdout:lines.put(line)
            finally:lines.put(None)
        self.reader=threading.Thread(target=drain,daemon=True);self.reader.start()
        if self._read(deadline)!="P24_READY":raise RuntimeError("Unsupported native resident protocol; rebuild solver")
    def run(self,args,board,profile,timeout):
        with self.lock:
            if self.timer:self.timer.cancel();self.timer=None
            if self.proc is not None and (self.proc.poll() is not None or self.state[1]!=profile or
                    self.state[2] is not None and time.monotonic()>=self.state[2]):
                self._close()
            deadline=time.monotonic()+timeout
            errors=deque(maxlen=20);result=[]
            try:
                if self.proc is None:self._start(deadline)
                self.state=("active",profile,None)
                def quote(a):
                    if "\n" in a or "\r" in a:raise ValueError("Invalid native argument")
                    return '"'+a.replace("\\","\\\\").replace('"','\\"')+'"'
                args=[*args,"--progress"]
                self.proc.stdin.write(str(len(args))+" "+" ".join(map(quote,args))+" "+board.strip()+"\n")
                self.proc.stdin.flush()
                while True:
                    line=self._read(deadline)
                    if line.startswith("P24_END\t"):
                        if line!="P24_END\t0":raise RuntimeError(("\n".join(errors) or "Native worker failed")[-1200:])
                        if not result:raise RuntimeError("Empty native worker result")
                        break
                    if line.startswith("P24_PROGRESS\t"):
                        self.progress(line);continue
                    if line.startswith("found=") or result and len(result)==1 and all(c in "LRUD" for c in line):
                        result.append(line)
                    else:errors.append(line)
                expiry=time.monotonic()+self.ttl
                self.state=("idle",profile,expiry)
                self.timer=threading.Timer(self.ttl,self._expire,args=(expiry,))
                self.timer.daemon=True;self.timer.start()
                return "\n".join(result)+"\n"
            except BaseException:
                self._close();raise
