"""Combine verified research witnesses only. This is not a time-limited solver score."""
from probe_report import out,ROOT,all_inputs,replay
import csv,sys
def witnesses():
    cases={i:(k,b) for i,k,*b in all_inputs()if i<=1050}
    pool=ROOT/'benchmarks/relative_cross'
    records={}
    for file in [pool/f'compact_{r}.csv' for r in (1,2,3)]+[out/(n+'.csv')for n in ('dual','diverse','wide','residual')]:
        for r in csv.DictReader(open(file)):
            if not r['path']:continue
            i=int(r['case'])
            if file.parent==pool:
                assert r['mode']=='25'
                i%=10000
            if i not in cases:continue
            k,b=cases[i]
            replay(b,r['path'])
            assert len(r['path'])>=k
            if i not in records or len(records[i]['path'])>len(r['path']):
                records[i]=dict(case=i,reference=k,length=len(r['path']),source=file.name,
                    variant=r.get('variant','25'),first=r.get('first',''),period=r.get('period',''),width=r.get('width',''),path=r['path'])
    assert cases.keys()==records.keys()
    for lo,hi in ((1,496),(1001,1050)):
        missed=[i for i in range(lo,hi+1) if records[i]['length']!=cases[i][0]]
        print('witnesses',hi-lo+1-len(missed),'of',hi-lo+1,'remaining',missed)
    return [records[i]for i in sorted(records)]
if __name__=='__main__':
    data=witnesses()
    path=out/'witnesses.csv'
    if sys.argv[1:]==['--write']:
        with open(path,'w')as f:
            writer=csv.DictWriter(f,list(data[0]),lineterminator='\n')
            writer.writeheader();writer.writerows(data)
    assert list(csv.DictReader(open(path)))==[{k:str(v)for k,v in d.items()}for d in data]
