from test9 import *
b,d=source(7,'p9_10_11')
ids=random.Random(650914).sample(sorted(b),24)
if len(sys.argv)>1:
    s=Path('../v8/v8.cpp').read_text().replace('73812','912473').replace('jump(218)','jump(882)').replace('pick(183023)','pick(7129753)').replace('"mix11_7.txt"','"../v8/mix11_7.txt"').replace('"weights.inc"','"../v8/weights.inc"')
    Path('repeat.cpp').write_text(s)
    subprocess.run(['g++','-O3','-std=c++20','-march=native','repeat.cpp','-o','/tmp/repeat9'],check=True)
    data=''.join(' '.join(map(str,[i,1,*b[i]]))+'\n' for i in ids)
    p=subprocess.run(['/tmp/repeat9','7','4.7','11'],text=True,capture_output=True,input=data,check=True)
    Path('repeat.csv').write_text(p.stdout)
raw=[r for tag in ('p11','p9_10') for r in csv.DictReader(open(tag+'.csv'))]
x,y=[{int(r['case']):int(r['length'])for r in raw if int(r['model'])==a and int(r['case']) in ids}for a in [0,63]]
r=list(csv.DictReader(open('repeat.csv')))
assert len(r)==len(ids)
z={}
for i,row in zip(ids,r):
    assert int(row['case'])==i and len(row['path'])==int(row['length']) and float(row['seconds'])<=5
    check(b[i],row['path'],7);z[i]=len(row['path'])
report(x,z,'seed change')
report({i:min(x[i],z[i])for i in ids},{i:min(x[i],y[i])for i in ids},'v8+v8 alternate seed -> v8+v9')
