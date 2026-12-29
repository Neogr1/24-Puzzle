"""Keep one solver process warm for the entire experiment."""
from pathlib import Path
import sys,subprocess
R=Path('research/fork24')
def run(script,args,stream):
    subprocess.run([sys.executable,str(R/script),*args],stdout=stream,check=True)
def submit(cmd):
    print(cmd,file=proc.stdin,flush=True)
    for status in proc.stderr:
        print(status,end='',file=log,flush=True)
        if status.startswith('done '+cmd.split()[1]+' '):return
    raise RuntimeError(cmd)
def play(name):
    for cmd in (R/name).read_text().splitlines():submit(cmd)
with open('report.log','w')as report,open('progress.log','w')as log,subprocess.Popen(['./fork'],stdin=subprocess.PIPE,stderr=subprocess.PIPE,text=True) as proc:
    try:
        play('start.txt')
        play('cal.txt')
        run('dev.py',['pick','combine'],report)
        play('live.txt')
        run('repeat.py',['prep'],None)
        play('repeat.txt')
        run('analyze.py',['combine'],report)
        run('check.py',['prep'],None)
        submit('extra extra other')
        run('check.py',['combine'],report)
        run('repeat.py',['combine'],report)
        run('second.py',['prep'],None)
        play('second.txt')
        run('second.py',['combine'],report)
        run('hold.py',['prep'],None)
        play('hold.txt')
        run('hold.py',['combine'],report)
    finally:
        proc.stdin.close()
if proc.returncode:raise RuntimeError(proc.returncode)
