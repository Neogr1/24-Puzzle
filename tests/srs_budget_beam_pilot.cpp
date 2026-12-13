#include "search.hpp"
#include "srs_budget_beam.hpp"
#include <iomanip>
#include <iostream>
#include <sstream>
using namespace p24;
using namespace p24::srs;
void audit(){
    Heuristic h;h.fast_lines=true;
    struct Entry{Board b;std::string witness;};
    std::vector<Entry> q{{goal(),""}};
    std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    for(size_t i=0;i<q.size();++i){auto [b,w]=q[i];if(w.size()==6)continue;int z=blank(b);
        for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;auto c=b;std::swap(c[z],c[p]);if(seen.emplace(pack(c),int(w.size()+1)).second)q.push_back({c,LABEL[m^1]+w});}}
    uint64_t edges=0;
    auto check=[&](Board b){auto a=axis_bound(b);if(a[0]+a[1]!=line_conflict(b))throw std::logic_error("axis sum");
        int z=blank(b);for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;auto next=axis_after(b,z,p,m,a);auto c=b;std::swap(c[z],c[p]);if(next!=axis_bound(c))throw std::logic_error("axis delta");++edges;}};
    for(auto [b,w]:q){check(b);auto c=counts(w),lo=directional_lower(b);if(!feasible(c,lo))throw std::logic_error("root bounds");
        if(b==goal())continue;
        for(int mode:{0,1,2,3}){BudgetStats st;std::string p;bool found=false;
            budget_pass(b,h,512,int(w.size()),c[0]+c[1],mode>0,1,Clock::now()+std::chrono::seconds(1),p,found,st,mode>=2,mode==3?4:0);
            if(!found||p.size()!=w.size()||!replay(b,p))throw std::logic_error("exact witness budget");}}
    DirectionMeet small(goal(),Clock::now()+std::chrono::seconds(2),4096,6,10000);
    small.audit();
    for(auto [b,w]:q){
        auto n=small.find(pack(b));
        if(!n||n->depth!=w.size())throw std::logic_error("meet BFS witness");
        if(w.empty())continue;
        auto cnt=counts(w);BudgetStats st;std::string p;bool found=false;
        budget_pass(b,h,512,int(w.size()),cnt[0]+cnt[1],true,1,Clock::now()+std::chrono::seconds(1),p,found,st,true,0,&small);
        if(!found||p.size()!=w.size()||!replay(b,p))throw std::logic_error("meet budget witness");
    }
    std::cout<<"PASS "<<small.size()<<" reverse suffix witnesses and exact BFS meetings\n";
    std::mt19937_64 rng(724);auto b=goal();for(int i=0;i<10000;++i){std::shuffle(b.begin(),b.end(),rng);check(b);}
    std::cout<<"PASS "<<q.size()<<" BFS witnesses, "<<edges<<" axis delta checks\n";
}
int main(int argc,char** argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=6)throw std::invalid_argument("usage: srs DB CORPUS seqbeam|srsbeam OFFSET COUNT");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    std::string mode=argv[3];if(mode!="seqbeam"&&mode!="srsbeam"&&mode!="adapt0"&&mode!="adapt1"&&mode!="adapt2"&&mode!="adapt3"&&mode!="meet200"&&mode!="meet500")throw std::invalid_argument("mode");
    std::ifstream f(argv[2]);if(!f)throw std::runtime_error("corpus");int offset=std::stoi(argv[4]),count=std::stoi(argv[5]),row=0;std::string line;
    std::cout<<"case,found,optimal,lower,length,expanded,seconds,peak_nodes,path,board,known_optimal,legal,inverse,duplicate,axis_pruned,bound,enqueued,dropped,passes,layers,improvements,meet_queries,meet_hits,meet_success,reverse_records,reverse_depth,reverse_seconds\n";
    while(std::getline(f,line)){if(line.empty()||line[0]=='#')continue;if(row++<offset)continue;if(count--<=0)break;
        std::istringstream in(line);int id,d;Board b{};if(!(in>>id>>d))throw std::logic_error("row");for(auto& t:b){int x;if(!(in>>x)||x<0||x>=N)throw std::logic_error("tile");t=uint8_t(x);}if(!solvable(b))throw std::logic_error("board");
        auto start=Clock::now();BudgetStats st;std::string p;bool found=false;int lower=h(b);
        if(mode.starts_with("meet")){
            auto stamp=Clock::now();DirectionMeet meet(b,std::min(start+std::chrono::seconds(5),stamp+std::chrono::milliseconds(std::stoi(mode.substr(4)))));
            st.reverse_seconds=std::chrono::duration<double>(Clock::now()-stamp).count();st.reverse_records=meet.size();st.reverse_depth=meet.depth();
            adaptive_budget_solve(b,h,3,start+std::chrono::seconds(5),p,found,st,&meet);
        }else if(mode.starts_with("adapt"))adaptive_budget_solve(b,h,mode.back()-'0',start+std::chrono::seconds(5),p,found,st);
        else budget_solve(b,h,mode=="srsbeam",start+std::chrono::seconds(5),p,found,st);
        if(st.legal!=st.inverse+st.duplicate+st.axis_pruned+st.bound+st.enqueued)throw std::logic_error("branch counts");
        if(found&&(!replay(b,p)||int(p.size())<lower||(d>=0&&int(p.size())<d)))throw std::logic_error("path");
        std::cout<<id<<','<<found<<','<<(found&&int(p.size())==lower)<<','<<lower<<','<<(found?int(p.size()):-1)<<','<<st.expanded<<','<<std::fixed<<std::setprecision(6)<<std::chrono::duration<double>(Clock::now()-start).count()<<','<<st.peak_records<<','<<p<<',';
        for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(b[i]);
        std::cout<<','<<d<<','<<st.legal<<','<<st.inverse<<','<<st.duplicate<<','<<st.axis_pruned<<','<<st.bound<<','<<st.enqueued<<','<<st.dropped<<','<<st.passes<<','<<st.layers<<','<<st.improvements<<','<<st.meet_queries<<','<<st.meet_hits<<','<<st.meet_success<<','<<st.reverse_records<<','<<st.reverse_depth<<','<<st.reverse_seconds<<'\n'<<std::flush;
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
