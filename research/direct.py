"""Prepare an unseeded fixed-width experiment or compare against forward search."""
from check_matrix import inputs
from path_audit import walk
import sys,csv,collections,statistics
boards=inputs('all.in')
if len(sys.argv)==1:
    for name,(limit,board) in boards.items():
        if name[0] in 'KU':print(name,181,board)
else:
    methods=collections.defaultdict(dict)
    for f in sys.argv[1:]:
        for name,w,flip,period,upper,expanded,sec,path in csv.reader(open(f)):
            assert int(upper)==181 and name in boards
            if path:walk(boards[name][1],path)
            r=methods[(int(w),int(flip),int(period))]
            assert name not in r
            r[name]=(len(path) if path else None,float(sec))
    for k,v in sorted(methods.items()):
        ref=methods[(k[0],181,0)]
        for tag in 'KU':
            names=[n for n in boards if n.startswith(tag)]
            assert all(n in v and n in ref for n in names)
            pairs=[(v[n][0],ref[n][0]) for n in names if v[n][0] and ref[n][0]]
            print(tag,k,'solved',sum(bool(v[n][0]) for n in names),'paired',len(pairs),'mean',round(statistics.mean(x for x,y in pairs),3),'W/T/L',*[sum((x>y)-(x<y)==s for x,y in pairs) for s in (-1,0,1)],'mean seconds',round(statistics.mean(v[n][1] for n in names),4))
