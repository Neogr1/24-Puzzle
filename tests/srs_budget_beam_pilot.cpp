#include "search.hpp"
#include "srs_block_composition.hpp"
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
        for(bool constrained:{false,true}){BudgetStats st;std::string p;bool found=false;
            budget_pass(b,h,512,int(w.size()),c[0]+c[1],constrained,1,Clock::now()+std::chrono::seconds(1),p,found,st);
            if(!found||p.size()!=w.size()||!replay(b,p))throw std::logic_error("exact witness budget");}}
    uint64_t block_checks=0;
    for(int z=0;z<N;++z){
        auto b=goal();std::swap(b[z],b[BLANK]);
        for(int k=1;k<=4;++k)for(const auto& x:block_table[z][k]){
            auto c=b;if(!apply_walk(c,x.text())||c!=x.apply(b)||blank(c)!=x.z||manhattan(c)-manhattan(b)!=x.md_delta(b))throw std::logic_error("block permutation");
            auto cnt=counts(x.text());if(cnt[0]+cnt[1]!=x.horiz||x.len!=k)throw std::logic_error("block counts");
            ++block_checks;
        }
    }
    for(auto [b,w]:q){if(w.empty())continue;auto c=counts(w);
        for(unsigned stride:{1u,2u,4u}){BudgetStats st;std::string p;bool found=false;
            block_pass(b,h,512,int(w.size()),c[0]+c[1],true,stride,1,Clock::now()+std::chrono::seconds(1),p,found,st);
            if(!found||p.size()!=w.size()||!replay(b,p))throw std::logic_error("block witness audit");
        }
    }
    std::cout<<"PASS "<<block_checks<<" block permutation checks and BFS stride witnesses\n";
    std::mt19937_64 rng(724);auto b=goal();for(int i=0;i<10000;++i){std::shuffle(b.begin(),b.end(),rng);check(b);for(const auto& x:block_table[blank(b)][4]){if(manhattan(x.apply(b))-manhattan(b)!=x.md_delta(b))throw std::logic_error("random block delta");}}
    std::cout<<"PASS "<<q.size()<<" BFS witnesses, "<<edges<<" axis delta checks\n";
}
int main(int argc,char** argv){try{
    if(argc==2&&std::string(argv[1])=="audit"){audit();return 0;}
    if(argc!=6)throw std::invalid_argument("usage: srs DB CORPUS seqbeam|srsbeam OFFSET COUNT");
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    std::string mode=argv[3];if(mode!="seqbeam"&&mode!="srsbeam"&&mode!="block1"&&mode!="block2"&&mode!="block4"&&mode!="select8"&&mode!="select16")throw std::invalid_argument("mode");
    std::ifstream f(argv[2]);if(!f)throw std::runtime_error("corpus");int offset=std::stoi(argv[4]),count=std::stoi(argv[5]),row=0;std::string line;
    std::cout<<"case,found,optimal,lower,length,expanded,seconds,peak_nodes,path,board,known_optimal,legal,inverse,duplicate,axis_pruned,bound,enqueued,dropped,passes,layers,improvements,screened\n";
    while(std::getline(f,line)){if(line.empty()||line[0]=='#')continue;if(row++<offset)continue;if(count--<=0)break;
        std::istringstream in(line);int id,d;Board b{};if(!(in>>id>>d))throw std::logic_error("row");for(auto& t:b){int x;if(!(in>>x)||x<0||x>=N)throw std::logic_error("tile");t=uint8_t(x);}if(!solvable(b))throw std::logic_error("board");
        auto start=Clock::now();BudgetStats st;std::string p;bool found=false;int lower=h(b);
        if(mode.starts_with("select"))block_solve(b,h,4,start+std::chrono::seconds(5),p,found,st,unsigned(std::stoi(mode.substr(6))));
        else if(mode.starts_with("block"))block_solve(b,h,unsigned(mode.back()-'0'),start+std::chrono::seconds(5),p,found,st);
        else budget_solve(b,h,mode=="srsbeam",start+std::chrono::seconds(5),p,found,st);
        if(st.legal!=st.inverse+st.duplicate+st.axis_pruned+st.bound+st.enqueued+st.screened)throw std::logic_error("branch counts");
        if(found&&(!replay(b,p)||int(p.size())<lower||(d>=0&&int(p.size())<d)))throw std::logic_error("path");
        std::cout<<id<<','<<found<<','<<(found&&int(p.size())==lower)<<','<<lower<<','<<(found?int(p.size()):-1)<<','<<st.expanded<<','<<std::fixed<<std::setprecision(6)<<std::chrono::duration<double>(Clock::now()-start).count()<<','<<st.peak_records<<','<<p<<',';
        for(int i=0;i<N;++i)std::cout<<(i?" ":"")<<int(b[i]);
        std::cout<<','<<d<<','<<st.legal<<','<<st.inverse<<','<<st.duplicate<<','<<st.axis_pruned<<','<<st.bound<<','<<st.enqueued<<','<<st.dropped<<','<<st.passes<<','<<st.layers<<','<<st.improvements<<','<<st.screened<<'\n'<<std::flush;
    }
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
