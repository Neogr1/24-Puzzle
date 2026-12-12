#include "bounded_polish.hpp"
#include <fstream>
#include <iomanip>
#include <sstream>
#include <unordered_set>
using namespace p24;
using Status=BoundedPolisher::Status;
using Clock=BoundedPolisher::Clock;
// Given certified d(parent), a legal neighbor has exact distance d-1 or d+1.
// A found path <= d-1 or COMPLETE bounded exhaustion distinguishes them.
struct Probe {int distance=-1;Status status=Status::deadline;uint64_t expanded=0,hits=0;std::string path;};
Probe classify(const Board& c,int d,const Heuristic& h,Clock::time_point deadline){
    if(d<1)throw std::logic_error("parent distance");
    BoundedPolisher p(c,h,1u<<16);Probe r;
    r.status=p.run(d-1,deadline);r.expanded=p.expanded();r.hits=p.hits();
    if(r.status==Status::found){r.path=p.path();if(int(r.path.size())!=d-1||!replay(c,r.path))throw std::logic_error("bad witness");r.distance=d-1;}
    else if(r.status==Status::exhausted)r.distance=d+1;
    return r;
}
void audit(){
    Heuristic h;h.fast_lines=true;
    std::vector<std::pair<Board,int>> q{{goal(),0}};std::unordered_map<Key,int,Hash> dist{{pack(goal()),0}};
    for(size_t i=0;i<q.size();++i){auto [b,d]=q[i];if(d==9)continue;int z=blank(b);for(int m=0;m<4;++m){int a=neighbor(z,m);if(a<0)continue;auto c=b;std::swap(c[z],c[a]);if(dist.emplace(pack(c),d+1).second)q.emplace_back(c,d+1);}}
    int checked=0,pos=0,neg=0;
    for(size_t i=1;i<q.size();i+=11){auto [b,d]=q[i];if(d>8)continue;int z=blank(b);for(int m=0;m<4;++m){int a=neighbor(z,m);if(a<0)continue;auto c=b;std::swap(c[z],c[a]);auto r=classify(c,d,h,Clock::now()+std::chrono::seconds(1));if(r.distance!=dist.at(pack(c)))throw std::logic_error("neighbor proof vs BFS");++checked;pos+=r.distance==d-1;neg+=r.distance==d+1;}}
    auto b=goal();std::swap(b[23],b[24]);auto r=classify(b,2,h,Clock::now()-std::chrono::seconds(1));if(r.distance!=-1||r.status!=Status::deadline)throw std::logic_error("timeout incorrectly labeled");
    std::cout<<"PASS "<<checked<<" neighbor distance proofs, shorter "<<pos<<", longer "<<neg<<", BFS "<<q.size()<<", timeout unlabeled\n";
}
int main(int argc,char** argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=4)throw std::invalid_argument("usage: neighbor_labels DB PROBE_TXT MILLISECONDS");
    int ms=std::stoi(argv[3]);if(ms<50||ms>5000)throw std::invalid_argument("probe budget");
    Heuristic h;h.fast_lines=h.lazy_partitions=true;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);
    std::ifstream f(argv[2]);if(!f)throw std::runtime_error("missing probes");
    std::cout<<"case,parent_distance,good_h,child_h,move_pos,good_pos,status,distance,expanded,cache_hits,seconds,path,board\n";
    std::string line;std::unordered_set<Key,Hash> seen;
    while(std::getline(f,line)){
        int i,d,gh,q,gq;Board b{};std::istringstream s(line);
        if(!(s>>i>>d>>gh>>q>>gq)||d<40)throw std::logic_error("bad probe");
        for(auto& t:b){int x;if(!(s>>x)||x<0||x>=N)throw std::logic_error("bad tile");t=uint8_t(x);}
        if(!solvable(b)||h(b)>d)throw std::logic_error("invalid parent");
        int z=blank(b);auto adjacent=[&](int p){for(int m=0;m<4;++m)if(neighbor(z,m)==p)return p>=0;return false;};
        if(q==gq||!adjacent(q)||!adjacent(gq))throw std::logic_error("invalid neighbor");
        auto c=b,g=b;std::swap(c[z],c[q]);std::swap(g[z],g[gq]);
        int ch=h(c);if(h(g)!=gh||gh>d-1||ch>d+1||!seen.insert(pack(c)).second)throw std::logic_error("probe h/duplicate");
        auto t=Clock::now();Probe r;std::string status="different_h";
        if(ch==gh){r=classify(c,d,h,t+std::chrono::milliseconds(ms));status=r.status==Status::found?"found":r.status==Status::exhausted?"exhausted":"timeout";}
        double sec=std::chrono::duration<double>(Clock::now()-t).count();
        std::cout<<i<<','<<d<<','<<gh<<','<<ch<<','<<q<<','<<gq<<','<<status<<','<<r.distance<<','<<r.expanded<<','<<r.hits<<','<<std::setprecision(9)<<sec<<','<<r.path<<',';
        for(int p=0;p<N;++p)std::cout<<(p?" ":"")<<int(c[p]);
        std::cout<<'\n';
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
