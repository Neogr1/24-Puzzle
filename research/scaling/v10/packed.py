from common import *
def pack(s):
    s=s.replace('struct Node{','using Tags=array<int16_t,37>;\nstruct Node{').replace('Board pos{},c{},d{};', 'Board pos{};Tags c{},d{};')
    s=s.replace('    int blend=10;', '''    struct Offset{uint8_t forward[6]{},inverse[4]{};int16_t diff[6]{},back[4]{};int8_t man=0;bool changed=false,near=false;};
    Offset updates[49][4][49]{};
    int blend=10;''')
    s=s.replace('        auto& [square', '        auto& [square')
    a=s.index('    inline int sq(')
    s=s[:s.rfind('    }',0,a)]+'''        if(idx==3)for(int z=0;z<n;z++)for(int m=0;m<4;m++){
            int q=adj[z][m];if(q<0)continue;
            auto place=[](int i,int x){int d=x-i;return d==0?1:d==1?10:d==7?100:d==8?1000:0;};
            for(int t=0;t<n;t++){
                auto& u=updates[z][m][t];
                u.man=dist[z][t]-dist[q][t];
                u.near=abs(m<2?2*(t/w)-z/w-q/w:2*(t%w)-z%w-q%w)<5;
                u.changed=code[t][z]!=code[t][q];
                for(int k=0;k<6;k++){
                    int i=squares[z][m][k];
                    u.forward[k]=k<num[z][m]?i-i/7:36;
                    if(k<num[z][m])u.diff[k]=(code[z][t]-9)*place(i,z)+(9-code[q][t])*place(i,q);
                }
                for(int k=0;k<4;k++){
                    int i=squares[t][4][k];
                    u.inverse[k]=k<num[t][4]?i-i/7:36;
                    if(k<num[t][4])u.back[k]=(code[t][z]-code[t][q])*place(i,t);
                }
            }
        }
    }
'''+s[s.index('    int around(',a):]
    s=s.replace('int full(const Board& b,int z,Board& c)const{','int full(const Board& b,int z,Tags& tags)const{ Board c{};')
    s=s.replace('val+=sq(c,i);','{int key=c[i]+10*c[i+1]+100*c[i+w]+1000*c[i+w+1];tags[i-i/w]=key;val+=active->square[key];}')
    i=s.index('        c.c[z]=')
    s=s[:i]+'''        const auto& u=updates[z][m][t];
        const auto& sq=active->square;
        #pragma GCC unroll 6
        for(int k=0;k<6;k++){
            int p=u.forward[k],old=a.c[p],now=old+u.diff[k];
            c.c[p]=now;v+=sq[now]-sq[old];
        }
        v+=active->single[t][z]-active->single[t][q];
        if(u.near)v+=around(c.pos,t,h)-around(a.pos,t,h);
        if(u.changed){
            #pragma GCC unroll 4
            for(int k=0;k<4;k++){
                int p=u.inverse[k],old=a.d[p],now=old+u.back[k];
                c.d[p]=now;v+=sq[now]-sq[old];
            }
        }
'''+s[s.index('        return a.score+10*v;',i):]
    s=s.replace('md=a.md+dist[a.z][tile]-dist[q][tile];','md=a.md+updates[a.z][m][tile].man;')
    s=s.replace('a.b=inv(a.b);a.z=z;a.score=initScore(a,rank);','swap(a.b,a.pos);swap(a.c,a.d);a.z=z;')
    s=s.replace('||c.hash!=hash(c.b,c.z)', '||c.hash!=hash(c.b,c.z)||copy.c!=c.c||copy.d!=c.d')
    return s
if __name__=='__main__':Path('packed.cpp').write_text(pack(instrument(v9)))
