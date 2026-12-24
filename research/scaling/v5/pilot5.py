from evaluate import *
def experiment(label,arms,secs,n=16):
    run.generate=dev
    run.run(label,n,0,lambda w:[('/tmp/pilot5',arms,secs,'r')])
    for w in (6,7):audit(label,w)
if __name__=='__main__':experiment('dev',list(range(9)),.6)
