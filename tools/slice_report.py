from score_cold_slice import *
def tables(data):
    def info(i,m):return metrics(data,i,m)
    def turns(i,m):return int(data[i,m]['turns'])
    def first(i,m):return info(i,m)['first'] or 300
    def switched(i):return data[i,'combo']['s']>=0
    for i in IDS:
        check(turns(i,'combo')==0,i)
        for m in MODES:
            check(turns(i,m)>=0 and (switched(i) or turns(i,m)==0),i)
    print('| 집단 | 정책 | 120초 도달 | 180초 도달 | 300초 도달 | 증명 | 초과 수 합 | 최초 도달 제한 평균(초) | 종료 평균(초) |')
    print('|---|---|---:|---:|---:|---:|---:|---:|---:|')
    for label,ids in [('기존 8',IDS[:8]),('추가 8',IDS[8:]),('전체 16',IDS)]:
        for m in ('combo','rr4','rr8','bias8'):
            a=[info(i,m) for i in ids]
            print('|',label,'|',m,'|',*[str(sum(q['at'+str(t)]==q['ref'] for q in a))+' |' for t in (120,180,300)],sum(q['proof'] for q in a),'|',sum(q['extra'] for q in a),'|',round(statistics.mean(first(i,m) for i in ids),2),'|',round(statistics.mean(data[i,m]['t'] for i in ids),2),'|')
    print('\n아래 각 칸은 최적 길이에 처음 도달한 초 단위 시각이다. × 뒤의 숫자는 마감 시 초과 수다. 전환하지 않은 행은 동일한 한 번의 실행을 네 열에 표시한다. 차례 수는 rr4, rr8, bias8 순서로 부분 트리에 예산을 배정한 횟수다.\n')
    print('| 번호 | 참조 | 전환 초 | 전환 길이/하한 | combo | rr4 | rr8 | bias8 | 차례 수 |\n|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
    for i in IDS:
        r=data[i,'combo']
        print('|',i,'|',r['d'],'|',round(r['s'],1) if switched(i) else '유지','|',r['pre_length']+'/'+r['pre_lower'] if switched(i) else '해당 없음','|',*[(str(round(first(i,m),1)) if info(i,m)['first'] is not None else '×+'+str(info(i,m)['extra']))+' |' for m in ('combo','rr4','rr8','bias8')],'/'.join(str(turns(i,m)) for m in ('rr4','rr8','bias8')),'|')
    for label,ids in [('기존',IDS[:8]),('추가',IDS[8:])]:
        active=[i for i in ids if switched(i)]
        opp=[i for i in active if int(data[i,'combo']['pre_length'])>data[i,'combo']['d']]
        reached=[i for i in opp if all(turns(i,m)>0 for m in MODES[:3])]
        print(f'\n{label} 8개 중 전환 {len(active)}개, 전환 시 단축 가능 {len(opp)}개, 그중 세 분할 방식이 모두 마지막 단계에 진입한 보드 {len(reached)}개.')
if __name__=='__main__':
    data=load(sys.argv[1])
    if len(sys.argv)>2:
        with open(sys.argv[2],'w') as f:
            w=csv.DictWriter(f,fieldnames=[k for k in next(iter(data.values())) if k not in ['trace','s','d','u','l','t']],extrasaction='ignore',lineterminator='\n')
            w.writeheader();w.writerows(data.values())
        check(data==load(sys.argv[2]),'roundtrip')
    tables(data)
