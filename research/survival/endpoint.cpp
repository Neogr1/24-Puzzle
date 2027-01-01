// PDB-free diagnostic. Choose the expansion endpoint independently per node.
// Store both permutations so all children have a canonical deduplication key.
#define RELATIVE_BEAM_LIBRARY
#include "../relative_beam.cpp"
#include "../neighbors/edge.hpp"
#include "access.hpp"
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
Answer solve(const Board& start,int width,int policy,const FastEdge& rank,int upper,
             int md_weight=0,int access_weight=0){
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
                if(md_weight){
                    int distance=0;
                    for(int p=0;p<N;++p)if(p!=b.z[0])distance+=md(p,b.board[0][p]);
                    b.score+=md_weight*distance;
                }
                if(access_weight){
                    for(int end=0;end<2;++end){
                        auto price=access_rank::measure(b.board[end],b.z[end]);
                        b.score+=access_weight*(price.sum+4*price.peak);
                    }
                }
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
    bool access=argc==3&&std::string(argv[2])=="access";
    bool confirm=argc==3&&std::string(argv[2])=="confirm";
    bool light=argc==3&&std::string(argv[2])=="light";
    if(argc>2&&!access&&!confirm&&!light)return 2;
    int width=argc>=2?std::stoi(argv[1]):2048;
    if(width<1||width>(confirm?32768:65536))return 2;
    FastEdge rank(mix_edge(EdgeRank(),EdgeRank("research/neighbors/easy.txt"),1));
    int i,u;
    Board b;
    std::string rest;
    std::cout<<"case,mode,width,expanded,path"<<(confirm?",seconds":"")<<'\n';
    unsigned trial=0;
    while(std::cin>>i>>u){
        for(auto& t:b){int x;if(!(std::cin>>x)||x<0||x>=25)return 2;t=x;}
        std::getline(std::cin,rest);
        if(!solvable(b)||b==goal()||u<2||u>181)return 2;
        if(light){
            auto r=solve(b,width,0,rank,u,rank.high+rank.low,100);
            std::cout<<i<<",0,"<<width<<','<<r.expanded<<','<<r.moves<<std::endl;
            continue;
        }
        if(confirm){
            // Rotate execution order. All four runs on a board use the same CPU.
            for(unsigned offset=0;offset<4;++offset){
                unsigned mode=(trial+offset)%4;
                int w=mode==3?2*width:width;
                auto start=Clock::now();
                auto r=solve(b,w,0,rank,u,mode?rank.high+rank.low:0,mode==2?100:0);
                double elapsed=std::chrono::duration<double>(Clock::now()-start).count();
                std::cout<<i<<','<<mode<<','<<w<<','<<r.expanded<<','<<r.moves<<','<<elapsed<<std::endl;
            }
            ++trial;
            continue;
        }
        for(int mode=0;mode<5;mode++){
            // Isolate the missing distance term from the new access score.
            constexpr int weights[]={0,0,40,100,200};
            auto r=access?solve(b,width,0,rank,u,mode?rank.high+rank.low:0,weights[mode])
                         :solve(b,width,mode,rank,u);
            std::cout<<i<<','<<mode<<','<<width<<','<<r.expanded<<','<<r.moves<<std::endl;
        }
    }
}
