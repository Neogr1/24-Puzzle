"""Generate a private beam variant, reusing the production replay, PDB and state transition code."""
from pathlib import Path
R=Path('research/relay')
out=Path('experiment')/R
out.mkdir(parents=True,exist_ok=True)
src=Path('experiment/research/relative_beam.cpp').read_text()
src=src[src.index('template<bool Cache=false,typename Ranking=std::nullptr_t> Answer run'):src.index('void audit(')]
src=src.replace('Answer run(', 'Answer braid(int policy,')
src=src.replace('using Node=WorkNode<Cache>;', 'struct Node:WorkNode<Cache>{uint8_t dir=0;};')
src=src.replace('    int side=0;', '')
src=src[:src.index('        bool flip=')]+src[src.index('        next.clear();'):]
src=src.replace('            if(flip)n.flip();','''            // A node carries its own active endpoint, independent of other nodes.
            int side=n.dir;
            bool flip=depth==0&&first==0;
            if(depth&&depth%period==0){
                int q=n.b[n.z];
                Board inv=inverse(n.b);
                auto options=[](const Board& b,int z,int prev){
                    int v=0;
                    for(int m=0;m<4;m++){
                        int x=neighbor(z,m);
                        if(x>=0&&m!=(prev^1))v+=1+4*(md(x,b[x])>md(z,b[x]));
                    }
                    return v;
                };
                int here=options(n.b,n.z,n.prev[side]),there=options(inv,q,n.prev[1-side]);
                switch(policy){
                  case 20:flip=there<=here;break;
                  case 21:flip=there>=here;break;
                  case 22:flip=there>here||here<4;break;
                  case 23:flip=(n.hash>>47)&1;break;
                  case 24:case 25:{
                    Eval other(atlas,inv,q);
                    Eval cur(atlas,n.b,n.z,n.groups);
                    int delta=other.sum[0]+other.sum[1]-cur.sum[0]-cur.sum[1];
                    flip=policy==24?delta>=0:delta<=0;break;
                  }
                  default:flip=true;
                }
            }
            if(flip){n.flip();side^=1;n.dir=side;}''')
src=src.replace('history.push_back({n.trace,uint8_t(side),n.prev[side]});','history.push_back({n.trace,n.dir,n.prev[n.dir]});')
src=src[:src.index('        if constexpr(requires{ranker->observe')]+src[src.index('    }\n    return ans;'):]
(out/'braid.hpp').write_text('namespace moving {\n'+src+'}\n')
s=(R/'lab.cpp').read_text().replace('struct Trial {','#include "braid.hpp"\nstruct Trial {')
s=s.replace('    Lens l{t};','''    if(t.method>=20)
        return moving::braid<true>(t.method,*atlas,b,t.width,t.first,t.period,upper+t.slack,end,&learned_pass);
    Lens l{t};''')
s=s.replace('int main(){','#include "clocked.hpp"\nint main(){')
s=s.replace('if(rows.empty()||trials.empty())','if(rows.empty()||(trials.empty()&&conf!="prior"))')
s=s.replace('            out<<"id,arm,expanded,seconds,path','''            if(rows.front().upper==-1){
                timed(rows,j,h,trials,out);
                out.close();_exit(0);
            }
            out<<"id,arm,expanded,seconds,path''')
(out/'driver.cpp').write_text(s)
(out/'clocked.hpp').write_text((R/'clocked.hpp').read_text())
