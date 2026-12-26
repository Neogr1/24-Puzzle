import numpy as np
from sklearn.linear_model import LogisticRegression
from sklearn.metrics import roc_auc_score
a=np.loadtxt('training.csv',delimiter=',')
ids,L,side,cut,span,md,live,diag,far,s1,s2,v,width,length,cost=a.T
X=np.array([span,md,live,diag,far,s1/1e4,s2/1e4,span**2/100,span*live/100,span*(span-md)/100,side,width,v==1,v==2,L]).T
y=(length>0)&(length<span)
print(len(a),len(set(ids)),y.mean())
for j in range(3):print(j,y[v==j].mean(),np.maximum(0,np.where(length==0,0,span-length))[v==j].mean())
for sel in (ids%5!=0,ids>=0):
    scale=X[sel].std(axis=0)
    model=LogisticRegression(max_iter=500,C=4).fit(X[sel]/scale,y[sel])
    coef=model.coef_[0]/scale
    if (~sel).any():print('validation AUC',roc_auc_score(y[~sel],X[~sel]@coef))
    print(coef)
np.savetxt('weights.inc',coef[:10],fmt='%.12g,')
