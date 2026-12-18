from score_refresh import *
data=load(sys.argv[1])
if len(sys.argv)>2:
    with open(sys.argv[2],'w') as f:
        w=csv.DictWriter(f,fieldnames=[k for k in next(iter(data.values())) if k not in ['trace','s','d','u','l','t']],extrasaction='ignore',lineterminator='\n')
        w.writeheader();w.writerows(data.values())
    check(data==load(sys.argv[2]),'roundtrip')
print('| 방식 | 60초 | 120초 | 180초 | 300초 | 증명 | 초과 수 합 | 제한 도달 평균 | 종료 평균 |')
print('|---|---:|---:|---:|---:|---:|---:|---:|---:|')
for m in MODES:
    a=[metrics(data,i,m) for i in IDS]
    print('|',m,'|',*[str(sum(q['at'+str(t)]==q['ref'] for q in a))+' |' for t in (60,120,180,300)],sum(q['proof'] for q in a),'|',sum(q['extra'] for q in a),'|',round(statistics.mean(q['first'] or 300 for q in a),2),'|',round(statistics.mean(data[i,m]['t'] for i in IDS),2),'|')
print('\n최적 길이에 처음 도달한 시각을 초로 표시한다. × 옆의 수는 300초 종료 시 남은 초과 수다. 별표는 추가 정방향 탐색에서 해가 짧아진 경우다.\n')
print('| 번호 | 참조 | 전환 초 | 전환 길이/하한 | combo | fresh12 | fresh30 | seed30 |\n|---:|---:|---:|---:|---:|---:|---:|---:|')
for i in IDS:
    r=data[i,'combo']
    def cell(m):
        a=data[i,m];q=metrics(data,i,m)
        improved=0<int(a['after_length'])<int(a['pre_length'])
        return (str(round(q['first'],1)) if q['first']!=None else '×+'+str(q['extra']))+('☆' if improved else '')+' |'
    print('|',i,'|',r['d'],'|',round(r['s'],1) if r['s']>=0 else '유지','|',r['pre_length']+'/'+r['pre_lower'] if r['s']>=0 else '해당 없음','|',*[cell(m) for m in MODES])
