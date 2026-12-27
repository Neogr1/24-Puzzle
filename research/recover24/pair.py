import subprocess,sys
from contextlib import ExitStack
def wait_for(p,prefix):
    for line in p.stderr:
        sys.stderr.write(line)
        if line.startswith(prefix):return
    raise RuntimeError(f'{prefix} missing, exit={p.wait()}')
with ExitStack() as s:
    procs={}
    for key,path in [('base','./runner'),('byte','./experiment/runner')]:
        procs[key]=s.enter_context(subprocess.Popen([path],text=True,stdin=subprocess.PIPE,stderr=subprocess.PIPE))
    try:
        for p in procs.values():wait_for(p,'ready ')
        for tag in ['base1','byte1','byte2','base2','baseL','byteL','byteR','baseR']:
            group=tag[-1];p=procs[tag[:-1]]
            cases={'L':'left','R':'right'}.get(group,'hard')
            print(cases,tag,0 if cases=='hard' else 33,8,file=p.stdin,flush=True)
            wait_for(p,'done '+tag+' ')
    finally:
        for p in procs.values():p.stdin.close()
