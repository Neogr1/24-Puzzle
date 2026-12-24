import csv,glob,statistics
for w in [6,7]:
 boards={int(r['case']):list(map(int,r['board'].split()))for r in csv.DictReader(open(f'../v3/paired/input{w}.csv'))}
 logs=[]
 for f in glob.glob(f'../v3/paired/new3{w}_*.csv'):
    for row in csv.DictReader(open(f)):
        b=boards[int(row['case'])];z=b.index(w*w-1);path=row['path'];s=[]
        for j,c in enumerate(path):
            ds=[abs(i//w-t//w)+abs(i%w-t%w)for i,t in enumerate(b)if i!=z]
            s.append([sum(ds),sum(x>0 for x in ds),sum(x*x for x in ds),len(path)-j-sum(ds)])
            q=z+dict(U=-w,D=w,L=-1,R=1)[c];b[z],b[q]=b[q],b[z];z=q
        logs.append(s)
 for i in range(10):
    print(w,i,[round(statistics.mean(a),1)for a in zip(*(s[len(s)*i//10]for s in logs))])
