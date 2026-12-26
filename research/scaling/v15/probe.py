import statistics as s,subprocess
data={}
out=subprocess.check_output(['/tmp/probe15'],stdin=open('../v9/strong.txt'),text=True)
for line in out.splitlines():
 d,x,y=map(int,line.split())
 data.setdefault(d,[]).append((x,y))
for d,obs in data.items():
 if d%20==0 or d<=10:
    print(d,len(obs),*[tuple(round(a/7850,2)for a in [s.mean(v),s.stdev(v),sorted(v)[int(len(v)*.9)]])for v in zip(*obs)])
