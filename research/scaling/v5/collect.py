from data import audit,csv
import statistics as st
# Preserve the global dev statistics and path witnesses compactly.
def collect():
    with open('screen.csv','w') as out:
        print('experiment,width,arm,count,solved,mean_solved,peak_seconds',file=out)
        for folder in ['dev','plans','ens','retrain']:
            with open(folder+'.csv','w')as raw:
                print('width,case,arm,lower,length,seconds,expanded,passes,rss_kib,path',file=raw)
                for w in (6,7):
                    boards,g=audit(folder,w)
                    for label,r in g.items():
                        assert set(boards)==set(r)
                        v=[int(x['length'])for x in r.values()if int(x['length'])>=0]
                        print(folder,w,label,len(r),len(v),round(st.mean(v),3)if v else '',max(float(x['seconds'])for x in r.values()),sep=',',file=out)
                        for i in sorted(r):print(w,*r[i].values(),sep=',',file=raw)
if __name__=='__main__':collect()
