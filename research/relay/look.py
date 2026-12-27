import csv,glob,sys
def read(n):
    return [r for p in sorted(glob.glob(n+'_[0-9].csv')or[n+'.csv'])for r in csv.DictReader(open(p))]
def view(n):
    rows=read(n)
    u=set()
    for j,line in enumerate(open(n+'.cfg' if n not in ('sweep','local','focuswide')else {'local':'braid.cfg','sweep':'screen.cfg','focuswide':'target.cfg'}[n])):
        a=[r for r in rows if int(r['arm'])==j]
        hits={int(r['id'])for r in a if r['path'] and len(r['path'])<uppers[int(r['id'])]}
        print(j,line.strip(),len(a),len(hits),round(sum(float(r['seconds'])for r in a),2),sorted(hits))
        u|=hits
    print('union',len(u))
if __name__=='__main__':
    uppers={int(k):int(v) for x in ['hard','focus']for k,v,*_ in map(str.split,open(x+'.in'))}
    for n in sys.argv[1:]:view(n)
