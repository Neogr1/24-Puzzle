import sys,json
from pathlib import Path
from score_quality import read_corpus,load_rows
cases,_=read_corpus(sys.argv[2])
a=load_rows(Path(sys.argv[1]),'warm2',cases)
b=load_rows(Path(sys.argv[1]),'mix3wide',cases)
def q(r):return r['length'] if r['found'] else float('inf')
pairs=[(q(b[i]),q(a[i])) for i in cases]
print(json.dumps({'wide_vs_warm2_wtl':[sum(x<y for x,y in pairs),sum(x==y for x,y in pairs),sum(x>y for x,y in pairs)],'both_solved':sum(a[i]['found'] and b[i]['found'] for i in cases),'changed':[{'case':i,'warm2':a[i]['length'],'wide':b[i]['length']} for i in cases if q(a[i])!=q(b[i])]},indent=2))
