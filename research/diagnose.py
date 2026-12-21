import csv,pathlib,statistics as st,sys,collections
from path_audit import spans,walk
from check_matrix import inputs
boards=inputs("all.in")
r,l,*files=sys.argv[1:]
base={}
for tag,d in (('D',pathlib.Path(r)/'deepcubea496_30s'),('K',pathlib.Path(l)/'korf50_30s'),('U',pathlib.Path(l)/'own_uniform100_30s')):
    for f in d.glob("rev8_*.csv"):
        for row in csv.DictReader(f.open()):
            key=tag+row['case']
            assert boards[key]==(int(row['length']),row['board'])
            base[key]=row
assert len(base)==646
for tag in 'DKU':
    paths={k:v['path'] for k,v in base.items() if k.startswith(tag)}
    methods=collections.defaultdict(list)
    for file in files:
        for k,w,f,p,u,count,sec,moves in csv.reader(open(file)):
            if not k.startswith(tag):continue
            assert int(u)==boards[k][0]
            if moves:
                assert len(moves)<int(u)
                walk(boards[k][1],moves)
                if len(moves)<len(paths[k]):paths[k]=moves
                methods[k].append((w,f,p))
    print(tag,'improvements',len(methods),'mean length',st.mean(map(len,paths.values())))
    if tag!='U':
        ex=[len(v)-int(base[k]['known_optimal']) for k,v in paths.items()]
        assert min(ex)>=0
        print('extra',collections.Counter(ex),st.mean(ex))
    for k in sorted(methods):
        row=base[k]
        segment=spans(walk(row['board'],row['path']),walk(row['board'],paths[k]))
        print(k,boards[k][0],len(paths[k]),row['known_optimal'],segment,methods[k])
