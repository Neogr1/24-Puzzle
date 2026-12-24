import sys
sys.path.insert(0,'../v2')
import run,csv
def sample(w,n,seed):
    return [(int(r['case']),-1,list(map(int,r['board'].split())))for r in csv.DictReader(open(f'../v2/external/input{w}.csv'))][:n]
run.generate=sample
if __name__=='__main__':run.run('dev',16,0,lambda w:[('/tmp/probe3',[0,1,2,3,4,5,6,12,13],.72,'p')])
