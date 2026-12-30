"""Independent path and cohort checks with only Python and archived repository files."""
import sys
from learn import train
from validate import pair,dev_eval,public
from width import plateau
if __name__=='__main__':
    if not __debug__:raise RuntimeError('enable assertions')
    train()
    plateau()
    from extend import extra
    extra()
    from checktail import validate_window
    validate_window()
    dev_eval("earlyDev")
    dev_eval('picked')
    from design import make
    make()
    dev_eval("tuned")
    dev_eval("slim")
    from choose import choose
    choose()
    pair()
    from webcheck import check
    check()
    from uncertainty import distribution
    distribution()
    from retest import evaluate
    evaluate()
    from repeat import repeat
    repeat()
    from measure import read,stats
    bounded='separate1 reused1 reused2 separate2 gridres widths repair restoration verify secondverify'.split()
    timed='picked earlyDev tuned slim controlA controlB modelA modelB webB webA afterA beforeA beforeB afterB orig1 test1 test2 orig2'.split()
    screens=[r for tag in bounded for r in read(tag)]
    runs=[r for tag in timed for r in read(tag)]
    assert len(screens)==3073 and len(runs)==1248
    print('bounded',len(screens),'returned paths',sum(bool(r['path'])for r in screens))
    print('all timed within limits',stats('all timed',dict(enumerate(runs))))
