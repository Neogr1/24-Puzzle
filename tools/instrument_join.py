"""Run after instrument_width. Build a separate experimental reverse beam."""
from pathlib import Path
s=Path('tests/timed_layer.hpp').read_text()
s=s[s.index('class LayerBeam'):].replace('LayerBeam','JoinBeam')
def replace(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
replace('    int discount=-1;', '''    const Rim* rim=nullptr;
    int offset=0;
    int discount=-1;''')
replace('int upper=found?int(best.size()):std::numeric_limits<int>::max();','''if(!rim||!found||offset<0)throw std::logic_error("missing rim");
        // h is a lower bound to the corner anchor, which is at most offset
        // moves from the actual destination. The incumbent ends at destination.
        int upper=int(best.size())+offset;''')
replace('if(start==goal()){best.clear();found=true;return true;}','if(start==goal())return false;')
a=s.index('                    if(k==target){')
b=s.index('                    unsigned rank=0;',a)
s=s[:a]+'''                    if(v<=Rim::radius+offset){
                        auto it=rim->ends.find(k);
                        if(it!=rim->ends.end()){
                            if(depth+1+it->second.size()<best.size()){
                                auto p=path(nodes,uint32_t(i));p+=LABEL[m];p+=it->second;
                                best=std::move(p);++stats.improvements;
                                return true;
                            }
                            // Exact remaining distance known. Cannot improve on this branch.
                            continue;
                        }
                    }
                    if(k==target)continue;
'''+s[b:]
Path('tests/join_layer.hpp').write_text('''#pragma once
#include "timed_layer.hpp"
#include "reverse_corner.hpp"
#include <unordered_map>
namespace p24 {
struct Rim {
    static constexpr int radius=10;
    std::unordered_map<Key,std::string,Hash> ends;
    Rim(Board b,Clock::time_point deadline){
        ends.reserve(32000);
        std::vector<Board> q{b};q.reserve(32000);
        ends.emplace(pack(b),"");
        for(size_t i=0;i<q.size();++i){
            if((i&127)==0&&Clock::now()>=deadline)break;
            auto u=q[i];int z=blank(u);
            auto tail=ends.at(pack(u));if(tail.size()==radius)break;
            for(int m=0;m<4;m++){
                int p=neighbor(z,m);if(p<0)continue;
                std::swap(u[p],u[z]);
                if(ends.emplace(pack(u),LABEL[m^1]+tail).second)q.push_back(u);
                std::swap(u[p],u[z]);
            }
        }
    }
};
''' + s)
