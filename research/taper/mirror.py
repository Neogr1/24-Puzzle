from measure import rows,dest,replay,sys,csv
# Reflect over the main diagonal, including the tile labels. Goal and exact distance are unchanged.
def tr(i):return 5*(i%5)+i//5
def inputs():
    for i,u,*b in rows():
        board=b[:-5]
        flipped=[tr(board[tr(j)]) for j in range(25)]
        assert [tr(flipped[tr(j)]) for j in range(25)]==board
        goal=b[-1].translate(str.maketrans('LRUD','UDLR'))
        replay(flipped,goal)
        yield i,u,flipped,b[-5:-1],goal
if __name__=='__main__':
    if sys.argv[1:]==['--input']:
        for i,u,b,params,path in inputs():print(i,u,*b,*params,path)
    else:
        target=dest/'mirror.csv'
        cases={i:(u,b)for i,u,b,*_ in inputs()}
        data={}
        for f in sys.argv[1:]or [target]:
            for r in csv.DictReader(open(f)):
                i=int(r['case']);u,b=cases[i]
                assert i not in data and int(r['upper'])==u
                if r['path']:replay(b,r['path']);assert len(r['path'])==u-2
                data[i]=r
        assert set(cases)==set(data)
        for i,r in sorted(data.items()):print('mirror',i,'match',bool(r['path']),'expanded',r['expanded'])
        if sys.argv[1:]:
            with open(target,'w')as f:
                w=csv.DictWriter(f,list(data[i]),lineterminator='\n');w.writeheader()
                w.writerows(data[i]for i in sorted(data))
