from audit import *
def uniform_check():
    one=audit('random816401','random48')
    two=audit('random965207','more48')
    b1=source(7,'random816401')[0]
    b2=source(7,'random965207')[0]
    assert len({tuple(b)for b in list(b1.values())+list(b2.values())})==96
    for r in two:r['case']=str(int(r['case'])+1000)
    print('expanded uniform sample, exploratory')
    compare(one+two)
if __name__=='__main__':
    if len(sys.argv)>1:trial(7,'random965207',4.7,'more48',[0,11],'/tmp/v8')
    uniform_check()
