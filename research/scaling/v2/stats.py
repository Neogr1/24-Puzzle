import csv,statistics as st,sys,math,random
from pathlib import Path
sys.path.insert(0,'..')
from bench import replay
def audit(folder,w):
    folder=Path(folder)
    boards={int(r['case']):list(map(int,r['board'].split()))for r in csv.DictReader(open(folder/f'input{w}.csv'))}
    groups={}
    for f in sorted(folder.glob(f'*{w}_*.csv')):
        for r in csv.DictReader(open(f)):
            i=int(r['case']);m=f.name[0]+r['arm'];g=groups.setdefault(m,{})
            assert i not in g
            v=int(r['length'])
            if v>=0:
                replay(boards[i],r['path'],w);assert len(r['path'])==v>=int(r['lower'])
            g[i]=r
    for m,g in groups.items():
        vs=[int(r['length'])for r in g.values()if int(r['length'])>=0]
        print(w,m,len(vs),len(g),round(st.mean(vs),2)if vs else None,max(float(r['seconds'])for r in g.values()),max(int(r['rss_kib'])for r in g.values())/1024)
    return boards,groups
if __name__=='__main__':
    for w in (6,7):audit(sys.argv[1],w)
