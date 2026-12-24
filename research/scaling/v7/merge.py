from pathlib import Path
import sys
w=int(sys.argv[1])
for k in map(int,sys.argv[2:]):
    data=[list(map(int,Path(f'line{k}_{a}s0_{w}.txt').read_text().split())) for a in (0,3)]
    assert len(data[0])==len(data[1])==w**4+10625+4**w
    Path(f'table{k}_{w}.txt').write_text(' '.join(str(round((a+b)*.5))for a,b in zip(*data))+'\n')
