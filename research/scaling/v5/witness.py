from evaluate import *
import subprocess,pickletools
from bench import replay
def wins(folders):
    for w in (6,7):
        b,d=read(w)
        raw=(Path(sys.argv[2])/'results'/f'puzzle{w*w-1}'/'results.pkl').read_bytes()
        arr=[]
        for op,v,k in pickletools.genops(raw):
            if isinstance(v,bytes)and len(v)==w*w:arr.append([(x-1)%(w*w) for x in v])
            if len(arr)==500:break
        assert arr==b
        for folder in folders:
            for r in csv.DictReader(open(f'{folder}/compare{w}.csv')):
                i=int(r['index'])
                if int(r['s1'])>=d[i]:continue
                yield w,i,b[i],d[i],int(r['s1'])
if __name__=='__main__':
    with open('witness.csv','w')as out:
        print('width,index,public,first,repeat,seconds,path',file=out)
        for w,i,b,d,n in wins(['test','confirm']):
            seq=(' '.join(map(str,[i,1,*b]))+'\n')*2
            res=subprocess.run(['taskset','-c','8','/tmp/solver',str(w),'4.70'],input=seq,text=True,capture_output=True,check=True)
            for r in csv.DictReader(res.stdout.splitlines()):
                replay(b,r['path'],w)
                assert len(r['path'])==int(r['length'])
                print(w,i,d,n,r['length'],r['seconds'],r['path'],sep=',',file=out,flush=True)
