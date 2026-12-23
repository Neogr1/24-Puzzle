"""Audit search diagnostics. Each case has a feasible reference, not an optimum."""
import csv
from statistics import mean, median
from probe import residual, replay, dest

def read(file, fields, expected, boards, strict):
    data = {}
    with open(dest/file) as f:
        for row in csv.DictReader(f):
            key = tuple(int(row[x]) for x in fields)
            assert key in expected and key not in data, key
            upper, board = boards[key[0]]
            path = row['path']
            assert int(row['expanded']) > 0
            if path:
                replay(board, path)
                assert len(path) < (upper if strict else 181)
                assert (upper-len(path))%2 == 0
            if 'lost' in row:
                assert 0 <= int(row['lost']) < upper
            else:
                assert int(row['width']) == 2048
            data[key] = row
    assert set(data) == expected
    return data

def main():
    if not __debug__: raise RuntimeError('run with assertions')
    boards = {i:(u,rest[:-1]) for i,u,*rest in residual()}
    assert len(boards)==36
    keys = {(i,j) for i in boards for j in range(5)}
    for name in ['open','endpoint']:
        rows = read(name+'.csv', ['case','mode'], keys, boards, name=='endpoint')
        for j in range(5):
            lengths=[len(rows[i,j]['path']) for i in boards]
            print(name,j,'paths',sum(bool(x) for x in lengths),'mean of returned',
                  round(mean(filter(bool,lengths)),3) if any(lengths) else None,
                  'expansions',sum(int(rows[i,j]['expanded']) for i in boards))
    seen=set()
    groups={}
    for file,profiles in [('probes.csv',range(4)),('offsets.csv',[4])]:
        keys={(i,j,p) for i in boards for j in range(10) for p in profiles}
        rows=read(file,['case','schedule','profile'],keys,boards,True)
        for p in profiles:
            a=[r for (i,j,k),r in rows.items() if k==p]
            hits={int(r['case']) for r in a if r['path']}
            losses=[int(r['lost']) for r in a if int(r['lost'])]
            print('profile',p,'hit runs',sum(bool(r['path']) for r in a),'boards',len(hits),
                  'loss median',median(losses),'by 40',sum(x<=40 for x in losses),
                  'losses',len(losses),'alternate hits',sum(bool(r['path']) and int(r['lost'])>0 for r in a),
                  'expanded',sum(int(r['expanded']) for r in a))
            print('by schedule',[sum(bool(rows[i,j,p]['path']) for i in boards) for j in range(10)])
            if p==4:
                print('new versus all previous',sorted(hits-seen))
                print('wins/ties/losses vs constant',len(hits-groups[0]),36-len(hits^groups[0]),len(groups[0]-hits))
            groups[p]=hits
            seen |= hits
    print('union',len(seen),'unrecovered',sorted(set(boards)-seen))

if __name__=='__main__':main()
