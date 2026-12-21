#define RELATIVE_BEAM_LIBRARY
#include "relative_beam.cpp"
#include <unordered_map>
int main(){
    Atlas a;
    audit(a);
    std::unordered_map<Key,int,Hash> d;
    std::vector<Board> q{goal()};
    d[pack(q.front())]=0;
    size_t solved=0;
    for(size_t i=0;i<q.size();i++){
        auto b=q[i];
        int dist=d.at(pack(b)),z=blank(b);
        State s{b,uint8_t(z)};
        for(int side=0;side<2;side++){
            if(Eval(a,s.b,s.z).bound()>dist)throw std::logic_error("BFS bound");
            s.flip();
        }
        if(s.b!=b||s.z!=z)throw std::logic_error("involution");
        if(dist&&i%7==0){
            for(int first:{-4,-8,0,1,3,181}){
                auto ans=run(a,b,128,first,first==1?2:0,dist+2);
                if(int(ans.moves.size())!=dist||!replay(b,ans.moves))throw std::logic_error("BFS witness");
                solved++;
            }
        }
        if(dist==12)continue;
        for(int m=0;m<4;m++){
            int p=neighbor(z,m);if(p<0)continue;
            auto child=b;std::swap(child[p],child[z]);
            if(d.emplace(pack(child),dist+1).second)q.push_back(child);
        }
    }
    std::cerr<<"BFS depth 12: "<<q.size()<<" states both orientations, "<<solved<<" replayed searches\n";
}
