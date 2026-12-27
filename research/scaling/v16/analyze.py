import numpy as np
a=np.loadtxt('train.dat')
for lo,hi in [(4,8),(8,16),(16,32),(32,64),(64,120),(120,1200)]:
 x=a[(a[:,12]>=lo)&(a[:,12]<hi)]
 if not len(x):continue
 print(lo,len(x),round(np.mean(x[:,2]>0),3),round(np.mean(x[:,3]),3),round(np.mean(x[:,1])),round(np.mean(x[:,2].clip(0)),3))
