// PDB-free diagnostic. Choose the expansion endpoint independently per node.
// Store both permutations so all children have a canonical deduplication key.
#define RELATIVE_BEAM_LIBRARY
#include "../relative_beam.cpp"
#include "../neighbors/edge.hpp"
struct PairNode {
    Board board[2];
    int z[2],last[2],score;
    uint32_t trace;
    uint64_t hash;
    int side;
    int pressure(int s)const{
        int down=0,n=0;
        for(int m=0;m<4;++m){
            int q=neighbor(z[s],m);
            if(q<0||m==(last[s]^1))continue;
            ++n;
            int t=board[s][q];
            down+=md(t,z[s])<md(t,q);
        }
        return 4*down+n;
    }
};
Answer solve(const Board& start,int width,int policy,const FastEdge& rank,int upper){
    PairNode root{{start,inverse(start)},{blank(start),24},{255,255},0,UINT32_MAX,0,0};
    std::vector<PairNode> layer{root},next;
    std::vector<Link> history;
    std::vector<int> slots(width*8);
    struct Entry{Key key;int z=-1;};
    std::vector<Entry> recent(width*16);
    Answer result;
    for(int d=0;d<upper-1&&!layer.empty();d++){
        next.clear();
        std::fill(slots.begin(),slots.end(),-1);
        for(auto& a:layer){
            ++result.expanded;
            int s=policy;
            if(policy==2)s=1^((d/24)&1);
            if(policy>=3){
                int delta=a.pressure(0)-a.pressure(1);
                s=delta==0?a.side:(policy==3?delta>0:delta<0);
            }
            int z=a.z[s];
            for(int m=0;m<4;++m){
                int q=neighbor(z,m);
                if(q<0||m==(a.last[s]^1))continue;
                auto b=a;
                int t=b.board[s][q];
                std::swap(b.board[s][z],b.board[s][q]);
                b.board[1-s][t]=z;
                b.board[1-s][b.z[1-s]]=q;
                b.z[s]=q;b.side=s;b.last[s]=m;
                if(b.board[0]==goal()){
                    result.moves=path(history,{a.trace,uint8_t(s),uint8_t(m)});
                    if(!replay(start,result.moves)||int(result.moves.size())!=d+1)throw std::logic_error("replay");
                    return result;
                }
                auto key=pack(b.board[0]);
                b.hash=Hash{}(key)^(b.z[0]*0x9e3779b97f4a7c15ULL);
                auto& old=recent[b.hash%recent.size()];
                if(old.z==b.z[0]&&old.key==key)continue;
                int i=b.hash%slots.size();
                while(slots[i]!=-1&&(next[slots[i]].z[0]!=b.z[0]||next[slots[i]].board[0]!=b.board[0]))
                    i=(i+1)%slots.size();
                if(slots[i]!=-1)continue;
                b.score=rank(b.board[0],b.z[0],0,0);
                slots[i]=next.size();next.push_back(b);
            }
        }
        if(int(next.size())>width){
            std::nth_element(next.begin(),next.begin()+width,next.end(),[](auto& a,auto& b){
                return a.score!=b.score?a.score<b.score:a.hash<b.hash;
            });
            next.resize(width);
        }
        for(auto& b:next){
            recent[b.hash%recent.size()]={pack(b.board[0]),b.z[0]};
            history.push_back({b.trace,uint8_t(b.side),uint8_t(b.last[b.side])});
            b.trace=history.size()-1;
        }
        next.swap(layer);
    }
    return result;
}
int main(int argc,char**argv){
    int width=argc==2?std::stoi(argv[1]):2048;
    if(width<1||width>65536)return 2;
    FastEdge rank(mix_edge(EdgeRank(),EdgeRank("research/neighbors/easy.txt"),1));
    int i,u;
    Board b;
    std::string rest;
    std::cout<<"case,mode,width,expanded,path\n";
    while(std::cin>>i>>u){
        for(auto& t:b){int x;if(!(std::cin>>x)||x<0||x>=25)return 2;t=x;}
        std::getline(std::cin,rest);
        if(!solvable(b)||b==goal()||u<2||u>181)return 2;
        for(int mode=0;mode<5;mode++){
            auto r=solve(b,width,mode,rank,u);
            std::cout<<i<<','<<mode<<','<<width<<','<<r.expanded<<','<<r.moves<<std::endl;
        }
    }
}
