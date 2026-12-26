from pathlib import Path
s=Path('schedule.cpp').read_text()
s=s.replace('int w,n,option=0,early=0;', 'static constexpr int w=7,n=49;int option=0,early=0;')
s=s.replace('explicit Puzzle(int width):w(width),n(w*w){','explicit Puzzle(int width){if(width!=7)throw logic_error("width");')
s=s.replace('    int sq(const Board& c,int i)const{return active->square[c[i]+10*c[i+1]+100*c[i+w]+1000*c[i+w+1]];}', '''    inline int sq(const Board& c,int i)const{
        int x=c[i]+10*c[i+1],y=c[i+w]+10*c[i+w+1];
        return active->square[x+100*y];
    }''')
s=s.replace('int i=squares[z][m][k];', 'int i=squares[z][m][k];')
s=s.replace('if(quad)for(int k=0;k<num[z][m];k++){', '''#pragma GCC unroll 6
        for(int k=0;k<num[z][m];k++){''')
s=s.replace('if(quad)for(int k=0;k<num[t][4];k++){', '''#pragma GCC unroll 4
            for(int k=0;k<num[t][4];k++){''')
s=s.replace('if(pairOn)','').replace('if(useReverse){','{').replace('}else v*=2;', '}')
s=s.replace('return a.score+blend*v+(blend==10?0:(10-blend)*(update(a,c,rank)-a.score));','return a.score+10*v;')
s=s.replace('return (10-blend)*priority(a.b,a.z,rank)+blend*v;', 'return 10*v;')
s=s.replace('if(c.b==target){','if(!md&&c.b==target){')
s=s.replace('if(bounded){','{').replace('if(bounded&&mdCheck','if(mdCheck')
s=s.replace('if(quad)for(int i=0;', 'for(int i=0;')
s=s.replace('if(w<6||w>7','if(w!=7')
s=s.replace('p.tables();','')
s=s.replace('for(int i=0;i<int(p.ensemble.size());i++)p.load(i,arg%10);','for(int i:{0,3,4,5})p.load(i,arg%10);')
s=s.replace('if(useReverse)v+=full(a.pos,a.b[a.z],a.d);\n        else v*=2;', 'v+=full(a.pos,a.b[a.z],a.d);')
s=s.replace('if(!idx)for(int k=0;', 'if(idx==3)for(int k=0;').replace('for(int i:{0,3,4,5})', 'for(int i:{3,4,5})')
s=s.replace('if(!p.valid(b)||arm<0||arm>=2)', 'if(!p.valid(b)||arm!=1)')
s=s.replace('        ifstream f(idx==5?', '        ifstream f(idx==5?')
Path('speed.cpp').write_text(s)
