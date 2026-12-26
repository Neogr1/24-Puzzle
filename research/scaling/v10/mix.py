from pathlib import Path
def read(p):return list(map(int,Path(p).read_text().split()))
old=read('../v8/mix11_7.txt')+[0]*3125
data=[read(f'edge{i}_7.txt')for i in range(8)]
assert all(len(r)==len(old)for r in data)
for i,ns in enumerate([data,data[1::2],data[4:]],1):
    Path(f'w{i}.txt').write_text(' '.join(str(round(sum(g)/len(g)))for g in zip(*ns))+'\n')
