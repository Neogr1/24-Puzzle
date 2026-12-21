"""One-arm public runs. The 5s new version and control ran in separate batches."""
import sys
from analyze import readpublic,load,report,DIR,ROOT,dump
names={'solo':9,'guard':0,'long':11}
def run(name,*src):
    cases=readpublic(ROOT/'benchmarks/deepcubea496.txt')
    if name=='compare':
        assert not src
        d=load([DIR/'solo.csv',DIR/'guard.csv'],cases,[0,9])
        report(d,[0,9],5)
        return
    m=names[name]
    out=DIR/(name+'.csv')
    paths=src or [out]
    d=load(paths,cases,[m])
    if src:dump([p[m] for p in d.values()],out)
    report(d,[m],30 if m==11 else 5)
if __name__=='__main__':run(*sys.argv[1:])
