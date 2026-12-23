from route import Path,sys,kind
import contextlib,io
with contextlib.redirect_stdout(io.StringIO()):
    from common import samples,best,pilot
from inputs import all_inputs
from measure import dest,csv,replay
def selected():
    for i,k,*b in all_inputs():
        if i in (351,420,1014,1018,1048):yield i,k+2,*b
    for i,b in pilot.items():
        u=samples['reserve',29][i]
        if u>best[i]:yield i+2000,u,*b
if __name__=='__main__':
    for row in selected():print(*row)
