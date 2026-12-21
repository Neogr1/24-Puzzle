"""Replay all nonempty outputs and count strict improvements, by source and schedule."""
import sys,csv,collections,statistics
from path_audit import walk
def inputs(file):
    states={}
    for line in open(file):
        name,limit,board=line.strip().split(maxsplit=2)
        assert name not in states
        states[name]=(int(limit),board)
    return states
def check(files,boards):
    by=collections.defaultdict(dict)
    for file in files:
        for name,width,first,period,upper,expanded,seconds,moves in csv.reader(open(file)):
            limit,board=boards[name]
            assert limit==int(upper)
            if moves:
                walk(board,moves)
                assert len(moves)<limit and (limit-len(moves))%2==0
            group=(name[0],int(width),int(first),int(period))
            assert name not in by[group]
            by[group][name]=(limit-len(moves) if moves else 0,float(seconds),int(expanded))
    total=collections.defaultdict(dict)
    print('set width first period trials improved saved mean_seconds mean_expanded cases')
    for group,rows in sorted(by.items()):
        wins=[k for k,v in rows.items() if v[0]]
        print(*group,len(rows),len(wins),sum(v[0] for v in rows.values()),round(statistics.mean(v[1] for v in rows.values()),4),round(statistics.mean(v[2] for v in rows.values())),','.join(sorted(wins)))
        for k,v in rows.items():total[k[0]][k]=max(total[k[0]].get(k,0),v[0])
    for k,d in sorted(total.items()):
        print('union',k,len(d),sum(v>0 for v in d.values()),sum(d.values()))
if __name__=='__main__':check(sys.argv[2:],inputs(sys.argv[1]))
