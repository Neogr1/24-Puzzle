"""Patch the generated experimental beam only. Raw h and pruning do not change."""
from pathlib import Path
p=Path('tests/join_layer.hpp')
s=p.read_text()
def change(old,new):
    global s
    assert s.count(old)==1,old
    s=s.replace(old,new)
change('    const Rim* rim=nullptr;', '''    const Rim* rim=nullptr;
    int weight=0;
    uint64_t cap=1500000;
    int delta[25][25]={};
    int correction(const Board& b)const{
        int v=0;for(int i=0;i<N;i++)if(b[i]!=BLANK)v+=delta[b[i]][i];return v;
    }
    // Temporary high byte stores MD(destination)-MD(anchor)+4.
    // Removed after selection. Parents have at most 180*65536+1 records.
    int key(const Node& n)const{
        return 2*int(n.h())+weight*(int(n.parent>>24)-4)+8;
    }
    void goal_rank(const Board& dest,int w){
        weight=w;
        for(int p=0;p<N;p++)if(dest[p]!=BLANK)for(int i=0;i<N;i++)
            delta[dest[p]][i]=md(i,p)-md(i,dest[p]);
    }''')
change('        const Key target=pack(goal());','''        int root_bias=correction(start)+4;
        const Key target=pack(goal());''')
change('                auto r=nodes[i];','''                if(stats.expanded>=cap)return false;
                auto r=nodes[i];''')
change('                double tile_sum=', '''                int bias=i==0?root_bias:int(r.rank());
                double tile_sum=''')
change('candidates.emplace_back(k,uint32_t(i),unsigned(v)', '''int child=bias+delta[tile][z]-delta[tile][q];
                    if(child<0||child>8||i>=(1u<<24))throw std::logic_error("rank encoding");
                    candidates.emplace_back(k,uint32_t(i)|(uint32_t(child)<<24),unsigned(v)''')
change('if(a.h()!=b.h())return a.h()<b.h();','if(key(a)!=key(b))return key(a)<key(b);')
a=s.index('            if(candidates.size()>width){')
b=s.index('            begin=nodes.size()',a)
v=s[a:b].replace('unsigned cutoff=0;','const int step=weight==1?2:4;unsigned cutoff=0;').replace('std::array<size_t,512>', 'std::array<size_t,2048>').replace('cutoff<511','cutoff<2047').replace('cutoff<=509','cutoff<=2043').replace('cutoff+2','cutoff+step').replace('n.h()','key(n)').replace('candidates[j].h()','key(candidates[j])')
s=s[:a]+v+'''            for(auto& n:candidates){
                auto bias=n.parent>>24;
                n.parent&=0xffffffu;
                n.meta=(n.meta&((1u<<17)-1))|(bias<<17);
            }
'''+s[b:]
p.write_text(s)
