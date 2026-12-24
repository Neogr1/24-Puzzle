import sys
sys.path[:0]=['../v3','../v2','..']
from pilot import run,sample
from stats import audit
import csv,statistics as st
def trial(name,n,arms,budget):
    run.generate=sample
    run.run(name,n,0,lambda w:[('/tmp/v4',arms,budget,'r')])
    for w in (6,7):audit(name,w)
if __name__=='__main__':trial('dev',16,[0,4,5,6,7,8,9,10,11,12,13,14,15,16,17],.35)
