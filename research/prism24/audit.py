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
