"""Retrospective reverse gain routing audit. Usage: python script.py artifact.zip.
Requires numpy and scikit-learn. No counterfactual solver claims."""
import zipfile,csv,io,sys,numpy as np
from sklearn.model_selection import StratifiedKFold
from sklearn.linear_model import LogisticRegression
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
from sklearn.metrics import roc_auc_score
with zipfile.ZipFile(sys.argv[1]) as z:
    r=sorted([r for n in z.namelist() if 'rev8_' in n and n.endswith('.csv') for r in csv.DictReader(io.StringIO(z.read(n).decode()))],key=lambda r:int(r['case']))
assert len(r)==496 and len({x['case'] for x in r})==496
a=lambda k:np.array([float(x[k]) for x in r])
seed=a('beam_seed');cut=a('corner_cut');gain=a('reverse_gain');t=a('reverse_seconds');gap=seed-a('forward_lower');eligible=t>0
print('eligible, improved, moves, seconds',sum(eligible),sum(gain>0),sum(gain),sum(t))
for lo,hi in [(0,12),(12,18),(18,22),(22,26),(26,100)]:
    m=eligible&(gap>=lo)&(gap<hi)
    print('band',lo,hi,sum(m),sum(gain[m]>0),sum(gain[m]),sum(t[m]))
for th in [16,18,20,22,24,26]:
    m=eligible&(gap>=th)
    print('threshold',th,sum(m),sum(gain[m]),sum(t[m]),sum(gain[m]>0))
X=np.column_stack([seed,gap,cut,a('beam_expanded'),a('beam_duplicate')/np.maximum(1,a('beam_legal')),a('beam_improvements'),a('beam_passes')])[eligible]
y=(gain[eligible]>0).astype(int);g=gain[eligible];tt=t[eligible];p=np.zeros(len(y))
for tr,te in StratifiedKFold(5,shuffle=True,random_state=42).split(X,y):
    model=make_pipeline(StandardScaler(),LogisticRegression(C=.1))
    model.fit(X[tr],y[tr]);p[te]=model.predict_proba(X[te])[:,1]
print('OOF AUC',roc_auc_score(y,p))
for k in [50,100,150,200,250,len(y)]:
    i=np.argsort(-p)[:k]
    print('top',k,sum(y[i]),sum(g[i]),sum(tt[i]))
