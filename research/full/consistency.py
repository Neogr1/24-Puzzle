"""Compare paired and standalone runs without mixing their returned paths."""
from analyze import DIR,ROOT,readpublic,load
from score import sign
from statistics import mean
inp=readpublic(ROOT/'benchmarks/deepcubea496.txt')
def read(name,arm):
    d=load([DIR/(name+'.csv')],inp,[arm])
    return {i:p[arm] for i,p in d.items()}
def show(name,d,budget):
    def col(x,cast=int):return [cast(v[x]) for v in d.values()]
    late=[i for i,r in d.items() if float(r['seconds'])>budget]
    hit={i for i,r in d.items() if r['length']==r['opt']}
    extra=[int(r['length'])-int(r['opt']) for r in d.values()]
    print(name,'solved',len(d),'exact',len(hit),'late',late,'on-time exact',len(hit.difference(late)),
          'mean/worst extra',round(mean(extra),4),max(extra),'passes',round(mean(col('passes')),2),
          'mean expanded',round(mean(sum(int(r[x]) for x in ['beam_e','rev_e','tail_e']) for r in d.values())))
    if budget==30 and name!='Rev8':
        d0=sum(int(r['rev'])==int(r['opt']) for r in d.values())
        print('before tail',d0,'improved',sum(int(r['rev'])>int(r['length']) for r in d.values()),'mean tail_s',round(mean(col('tail_s',float)),3))
    return hit
def pair(a,b):
    vals=[int(a[i]['length'])-int(b[i]['length']) for i in inp]
    w,l=sum(x>0 for x in vals),sum(x<0 for x in vals)
    print('second vs first',w,vals.count(0),l,'saved',sum(vals),'p',round(sign(w,l),9))
    print('exact gain/loss',sum(a[i]['length']!=a[i]['opt'] and b[i]['length']==b[i]['opt'] for i in inp),sum(a[i]['length']==a[i]['opt'] and b[i]['length']!=b[i]['opt'] for i in inp))
def main():
    s5=read('solo',9); s30=read('long',11)
    p5=read('rank_9',9); p30=read('learned_10',10)
    control=read('learned_0',0)
    show('Guard100',read('rank_0',0),5)
    show('unlearned',read('rank_8',8),5)
    show('Rev8',control,30)
    a=show('local 5s',s5,5); b=show('paired 5s',p5,5)
    c=show('local 30s',s30,30); d=show('paired 30s',p30,30)
    print('input matched twice at 5s/30s',len(a&b),len(c&d))
    print('paired 5s to 30s');pair(p5,p30)
    print('local 5s to 30s');pair(s5,s30)
    misses=set(inp)-(c|d)
    print('missed in both 30s runs',sorted(misses))
    print('of these already exact on Rev8',sorted(i for i in misses if control[i]['length']==control[i]['opt']))
    for thr in [98,100]:
        hard={i for i,(k,b) in inp.items() if k>=thr}
        print('distance >=',thr,'n',len(hard),'persistent misses',len(misses&hard))
    for label,x,y in [('Rev8 vs learned 30',control,p30),('Guard vs learned 5',read('rank_0',0),p5)]:
        print(label)
        for name,keys in [('all',inp),('hard',[i for i,(k,b) in inp.items() if k>=98])]:
            print(name,[(sum(r[i]['opt']==r[i]['length'] for i in keys),sum(int(r[i]['length'])-int(r[i]['opt']) for i in keys)) for r in (x,y)])
if __name__=='__main__':main()
