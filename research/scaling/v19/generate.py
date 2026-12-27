import sys
sys.path.insert(0,'../v16')
from gen import base,save
save(base,'base')
s=open('fixedbase.cpp').read().replace('struct Puzzle{','struct Puzzle{int force=-1;')
a=s.index('++out.expanded;')
s=s[:a]+s[a:].replace('int q=adj[a.z][m];','if(depth==0&&m!=force)continue;int q=adj[a.z][m];',1)
open('teacher.h','w').write(s[:s.index('int main(')])
