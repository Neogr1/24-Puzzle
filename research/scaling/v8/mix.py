from pathlib import Path
import sys
w=int(sys.argv[1])
ref=list(map(int,Path(f'../v6/a6_{w}.txt').read_text().split()))
data=[list(map(int,Path(f'teacher{i}_{w}.txt').read_text().split()))for i in range(8)]
assert all(len(x)==len(ref)for x in data)
for i,g in enumerate([data,data[:4],data[4:],data[::2],data[1::2],data[:2]+data[4:6],data[2:4]+data[6:],data[::4],data[3::4]],1):
    for k in [0,1]:
        vs=[str(round((sum(x)/len(x)+k*a)/(k+1)))for x,a in zip(zip(*g),ref)]
        Path(f'mix{i+10*k}_{w}.txt').write_text(' '.join(vs)+'\n')
