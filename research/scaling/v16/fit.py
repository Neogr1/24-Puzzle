import numpy as np, sklearn
from sklearn.ensemble import GradientBoostingClassifier,GradientBoostingRegressor
print('sklearn',sklearn.__version__)
a=np.loadtxt('train.dat');assert a.shape[1]==36 and len(np.unique(a[:,0]))==160
X=a[:,4:];print('trials',len(a),'improved',(a[:,2]>0).sum(),'found',a[:,3].sum(),'mean nodes',a[:,1].mean())
with open('tables.inc','w')as out:
 for num in range(3):
    if num==0:
        m=GradientBoostingClassifier(n_estimators=52,max_depth=3,learning_rate=.09,min_samples_leaf=40,random_state=13)
        y=a[:,2]>0
    else:
        m=GradientBoostingRegressor(n_estimators=44,max_depth=3,learning_rate=.1,min_samples_leaf=50,random_state=13)
        y=np.log(1000+a[:,1]) if num==1 else np.minimum(10,np.maximum(a[:,2],0))
    sel=a[:,0]<128
    m.fit(X[sel],y[sel])
    hold=a[~sel]
    val=m.decision_function(X[~sel]) if num==0 else m.predict(X[~sel])
    print('held-out',num,len(hold),'gain quartiles',*[round(np.maximum(0,g[:,2]).mean(),3)for g in np.array_split(hold[val.argsort()],4)])
    m.fit(X,y)
    print('top features',list(map(int,m.feature_importances_.argsort()[::-1][:7])))
    print('static constexpr Entry tree%d[][16]={'%num,file=out)
    for est in m.estimators_[:,0]:
        t=est.tree_
        print('{'+','.join('{%d,%d,%d,%.8g}'%(t.feature[i],max(0,t.children_left[i]),max(0,t.children_right[i]),t.threshold[i] if t.feature[i]>=0 else t.value[i,0,0]*m.learning_rate)for i in range(t.node_count))+'},',file=out)
    print('};',file=out)
