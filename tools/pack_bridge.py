"""Pack local measurements to CSV and restore raw outputs for auditing."""
import sys,csv
from pathlib import Path
def pack(target,paths):
    with open(target,'w') as f:
        w=None
        for name in paths:
            with open(name) as source:
                for r in csv.DictReader(source):
                    if w is None:
                        w=csv.DictWriter(f,fieldnames=['run']+list(r),lineterminator='\n')
                        w.writeheader()
                    if r['policy']!='gen':r['alternative']=''
                    w.writerow(dict(run=Path(name).name,**r))
def unpack(path,inp,root):
    pairs={i:(x,y) for i,d,x,y,*rest in map(str.split,open(inp))}
    root=Path(root);root.mkdir(parents=True,exist_ok=True)
    files={};alt={}
    with open(path) as f:
        for r in csv.DictReader(f):
            name=r.pop('run');i=r['case'];tag=r['policy']
            if Path(name).name!=name or not name.endswith('.csv'):raise ValueError(name)
            if tag=='gen':alt[name,i]=r['alternative']
            else:r['alternative']=pairs[i][0] if tag=='AA' else alt.get((name,i),pairs[i][1])
            files.setdefault(name,[]).append(r)
    for name,rows in files.items():
        with open(root/name,'x') as out:
            w=csv.DictWriter(out,fieldnames=list(rows[0]),lineterminator='\n');w.writeheader();w.writerows(rows)
if __name__=='__main__':
    if sys.argv[1]=='pack':pack(sys.argv[2],sys.argv[3:])
    elif sys.argv[1]=='unpack':unpack(*sys.argv[2:])
    else:raise ValueError('pack or unpack')
