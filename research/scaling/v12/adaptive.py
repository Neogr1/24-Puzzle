from pathlib import Path
s=Path('dynamic.cc').read_text()
body=s[s.index('        uint64_t masks'):s.index('    };')].replace('p.pdb.groups','pdb.groups')
src=Path('opportunity.cpp').read_text().replace('    Patterns pdb;', '''    int pick(const Board& pos,int hole)const{
'''+body+'''    }
    int estimate(const Board& pos,int hole)const{
        if(pdb.mode%10!=5)return pdb.sum(pos,hole);
        Board b=inv(pos);
        return max(pick(pos,hole),pick(b,pos[hole]));
    }
    Patterns pdb;''')
src=src.replace('int gap=pdb.sum(a.pos,a.b[a.z]);','int gap=estimate(a.pos,a.b[a.z]);').replace('int gap=pdb.sum(inv(r),','int gap=estimate(inv(r),')
Path('adaptive.cpp').write_text(src)
