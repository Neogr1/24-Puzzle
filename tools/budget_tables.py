from score_budget import *
def table(data,keys):
    print('| 초 | 정책 | 해결 | 참조 일치 | 증명 | 평균 길이 | 평균 초과 | 평균 오차 | 최대 초과 | 평균 초 | P95 초 | 최대 초 | 초과 건 | RSS MiB |')
    print('|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
    for t,m in keys:
        rr=[data[t,m,i] for i in range(1,497)]
        a=[r for r in rr if r['found']]
        ex=[r['length']-r['ref'] for r in a]
        times=sorted(q['elapsed'] for q in rr)
        avg=statistics.mean
        print(f"| {t} | {m} | {len(a)} | {ex.count(0)} ({ex.count(0)/4.96:.2f}%) | {sum(q['length']==q['lower'] for q in a)} | {avg(q['length'] for q in a):.3f} | {avg(ex):.3f} | {100*avg((q['length']-q['ref'])/q['ref'] for q in a):.4f}% | {max(ex)} | {avg(times):.3f} | {times[471]:.3f} | {times[-1]:.3f} | {sum(v>t for v in times)} | {max(q['rss_kib'] for q in rr)/1024:.1f} |")
def paired(data,base,keys):
    print('\n| 기준 | 비교 | 단축 | 동일 | 악화 | 순 단축 수 | 검증된 경로 길이 기준 |'.replace(' 검증된 경로 길이 기준 |',''))
    print('|---|---|---:|---:|---:|---:|')
    for k in keys:
        delta=[data[base+(i,)]['length']-data[k+(i,)]['length'] for i in range(1,497) if data[base+(i,)]['found'] and data[k+(i,)]['found']]
        print('|',*base,'|',*k,'|',sum(x>0 for x in delta),'|',delta.count(0),'|',sum(x<0 for x in delta),'|',sum(delta),'|')
def save(data,keys,path):
    with open(path,'w') as f:
        w=csv.writer(f,lineterminator='\n')
        w.writerow(['case','ref']+[str(t)+'s_'+m+'_'+col for t,m in keys for col in ('length','lower','ms')])
        for i in range(1,497):
            row=[i,data[keys[0]+(i,)]['ref']]
            for k in keys:
                r=data[k+(i,)];row.extend((r['length'],r['lower'],round(r['elapsed']*1000)))
            w.writerow(row)
if __name__=='__main__':
    beam='--beam' in sys.argv
    data=load(sys.argv[1],beam)
    if not beam:complete(data)
    keys=[(5,m) for m in ['orig','cap8','cap16','quota']] if beam else [(5,'rev8'),(5,'warm'),(30,'rev8'),(30,'warm'),(30,'split14'),(30,'split20')]
    table(data,keys)
    if beam:paired(data,keys[0],keys[1:])
    else:
        paired(data,keys[0],keys[1:3]);paired(data,keys[2],keys[3:])
    save(data,keys,sys.argv[2])
