from bench import *
b=dict(list(source('fresh').items())[:24])
data=''.join(' '.join(map(str,[i,1,*v]))+'\n' for i,v in b.items())
p=subprocess.run(['/tmp/fixedClean','7','1.7','0'],input=data,capture_output=True,text=True,check=True)
for r in csv.DictReader(p.stdout.splitlines()):
    check(b[int(r['case'])],r['path'],7)
with open('window.csv','w')as f:
    f.write('case,step,score,regular,r_gain,half,h_gain,double,d_gain\n')
    f.write('\n'.join(p.stderr.splitlines()[1:])+'\n')
