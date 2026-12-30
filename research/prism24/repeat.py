"""Post-hoc diagnostic, never included in the 128-board score."""
from retest import second
from measure import timed,sys
from data24 import dump
def repeat():
    d,g=second()
    keys=sorted([704017,701030,703009,351,20174,424,71019,10043])
    if 'prep' in sys.argv:
        dump('repeat',d,keys);return
    tags=['orig1','test1','test2','orig2']
    runs=[timed(tag,d,keys) for tag in tags]
    for k in keys:
        print('repeat',k,'lengths',*[len(a[k]['path'])for a in runs],'opening s',*[a[k]['open_s']for a in runs])
if __name__=='__main__':repeat()
