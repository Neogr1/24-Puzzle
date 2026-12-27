import subprocess,sys
from contextlib import ExitStack
with ExitStack() as s:
    procs={}
    for key,path in [('base','./runner'),('add','./more')]:
        procs[key]=s.enter_context(subprocess.Popen([path],text=True,stdin=subprocess.PIPE,stderr=subprocess.PIPE))
    def wait_for(p,prefix):
        for line in p.stderr:
            print(line.strip(),flush=True)
            if line.startswith(prefix):return
        raise RuntimeError(f'{prefix} missing')
    try:
        for p in procs.values():wait_for(p,'ready ')
        for tag in ['addX','baseX','baseY','addY']:
            p=procs[tag[:-1]]
            print(tag[-1],tag,33,8,file=p.stdin,flush=True)
            wait_for(p,'done '+tag+' ')
    finally:
        for p in procs.values():p.stdin.close()
