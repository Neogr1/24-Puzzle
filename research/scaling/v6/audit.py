from public import *
from run import check,csv,st
def audit(root,w,g,arms):
    states,refs=public(w,root)
    rows=list(csv.DictReader(open(f'split{g}/out{w}.csv')))
    expected={(i,a) for a in arms for i in range(g,500,12)}
    for r in rows:
        i,a=int(r['case']),int(r['model'])
        expected.remove((i,a))
        assert int(r['public'])==refs[i] and int(r['length'])==len(r['path'])
        assert int(r['lower'])<=int(r['length']) and 0<float(r['seconds'])<=5
        check(states[i],r['path'],w)
    assert not expected
    for a in arms:
        x=[r for r in rows if int(r['model'])==a]
        print('split',g,w,a,'n',len(x),'mean passes %.1f'%st.mean(int(r['passes']) for r in x),
              'wins',[(int(r['case']),int(r['public']),int(r['length']))for r in x if int(r['length'])<int(r['public'])])
if __name__=='__main__':
    for g,w,arms in [(8,7,[0,3]),(9,7,[0,106]),(9,6,[0,106]),(10,7,[0,106])]:
        audit(Path(sys.argv[1]),w,g,arms)
