from pathlib import Path
def numbers(p):return [int(i)for i in Path(p).read_text().split()]
def save(p,xs):
    assert len(set(map(len,xs)))==1
    Path(p).write_text(' '.join(str(round(sum(x)/len(xs)))for x in zip(*xs))+'\n')
for w in [6,7]:
    g=[[numbers(f'mean{a}s{i}_{w}.txt')for i in [0,1]]for a in [0,3]]
    for k,x in enumerate([*g,g[0]+g[1],g[1]+[numbers(f'../v5/refined/lut{w}.txt')]],start=4):
        save(f'a{k}_{w}.txt',x)
