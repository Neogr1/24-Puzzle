import numpy as np
from sklearn.ensemble import GradientBoostingClassifier
a=np.loadtxt('train.dat')
train=a[:,0]<128
x=a[:,4:];y=a[:,2]>0
m=GradientBoostingClassifier(n_estimators=52,max_depth=3,learning_rate=.09,min_samples_leaf=40,random_state=13)
m.fit(x[train],y[train])
hold=a[~train]
val=m.decision_function(x[~train])
for lo,hi in [(4,1200),(4,8),(8,16),(16,32),(32,64),(64,1200)]:
 idx=np.flatnonzero((hold[:,12]>=lo)&(hold[:,12]<hi))
 if len(idx)==0:continue
 top=np.array_split(idx[val[idx].argsort()],4)
 print(lo,len(idx),'positive gain',*[round(hold[g,2].clip(0).mean(),4)for g in top],'success',*[round((hold[g,2]>0).mean(),4)for g in top])
