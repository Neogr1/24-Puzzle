import numpy as np
for i in (4,5):
    a,b=np.loadtxt('/tmp/d'+str(i)).T
    for j in [0,5,10,20,40,60,80,100,120,140,160,180,200,220,240,260,280,300]:
        keep=a==j
        print(i,j,sum(keep),np.round(np.percentile((b-a*(7850 if i==5 else 7900))[keep],[15,50,85])/1000,1))
