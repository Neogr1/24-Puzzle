from pathlib import Path
s=Path('../v11/v11.cpp').read_text().replace('struct Puzzle{','#include "pdb.h"\nstruct Puzzle{\n    Patterns pdb;int pass=0;')
s=s.replace('int md=0;};','int md=0,gap=0;};').replace('int parent,md,score;uint8_t m,q;','int parent,md,score;uint8_t m,q;int gap=0;')
s=s.replace('c=a;c.md=e.md;', 'c=a;c.md=e.md;c.gap=e.gap;')
s=s.replace('root.hash=hash(b,root.z);','''root.hash=hash(b,root.z);
        int stage=pdb.mode/10;
        bool on=pdb.mode&&(stage==0||(stage==1&&pass<4)||(stage==2&&pass>=4)||(stage==3&&pass%3==0));
        if(on)root.gap=pdb.sum(root.pos,root.b[root.z]);''')
s=s.replace('a.hash=hash(a.b,z);}', 'a.hash=hash(a.b,z);if(on)a.gap=pdb.sum(a.pos,a.b[a.z]);}')
s=s.replace('                    moves[keys.size()]={hash1,at,md,score,uint8_t(m),uint8_t(q)};', '''                    int gap=0;
                    if(on){
                        gap=a.gap+pdb.delta(a.pos,h,t,q,z);
                        if(pdb.mode%10==1&&md+gap+depth+1>=upper)continue;
#ifdef VERIFY
                        if(gap!=pdb.sum(c.pos,h))throw logic_error("pdb delta");
#endif
                    }
                    moves[keys.size()]={hash1,at,md,score,uint8_t(m),uint8_t(q),gap};''')
s=s.replace('keys.push_back({score,int(keys.size()),hash1});','keys.push_back({score+pdb.weight*gap,int(keys.size()),hash1});')
s=s.replace('            auto got=beam(', '            pass=j;auto got=beam(').replace('        ans.path=champion;step[4]','        pass=999;ans.path=champion;step[4]')
s=s.replace('p.option=stoi(argv[3]);if(p.option!=0&&p.option!=5)return 2;', 'p.option=5;p.pdb.load(stoi(argv[3]));')
s=s.replace('<<" groups="<<0','<<" groups="<<p.pdb.groups.size()')
Path('v12.cpp').write_text(s)
