"""Evaluate complementarity of short and wide passes on development states."""
from prep import dev
def coverage(read):
    d=dev()
    remaining={int(r['id'])for r in read('labels')if int(r['opening'])>d[int(r['id'])][1]}
    modes={}
    for tag in ['route','broad','retry']:
        for r in read(tag):
            key=tag+str(r['arm'])
            modes.setdefault(key,set())
            if r['path']:modes[key].add(int(r['id']))
    for m in ['route0','route1','route2']:
        remaining-=modes[m]
    print('after first three',sorted(remaining))
    for k,s in modes.items():
        if s&remaining:print(k,sorted(s&remaining))
    for i in sorted(remaining):print(i,sorted(k for k,s in modes.items() if i in s))
if __name__=='__main__':
    from analyze import read
    coverage(read)
