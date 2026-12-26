from pathlib import Path
def read(file):
    return list(map(int,Path(file).read_text().split()))
orig=read('../v8/mix11_7.txt')
ref=read('../v6/a6_7.txt')
data=[read(f'teacher{i}_7.txt')for i in range(8)]
assert all(len(x)==len(orig)for x in data)
for i,g in enumerate([data,data[1::2],data[4:]],1):
    for j,base in enumerate([None,ref,orig]):
        v=[str(round((sum(x)/len(x)+a)/(1 if base is None else 2))) for x,a in zip(zip(*g),base or [0]*len(orig))]
        Path(f'dist{i+3*j}.txt').write_text(' '.join(v)+'\n')
