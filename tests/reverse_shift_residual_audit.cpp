#include "reverse_shift_residual.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <unordered_map>
using namespace p24;
using Clock=std::chrono::steady_clock;
struct Item{Board b;int d;std::array<int,25> cost{};std::array<int,48> axis{};};
std::vector<Item> bfs(){
    std::vector<Item> q{{goal(),0,{}}};std::unordered_map<Key,int,Hash> seen{{pack(goal()),0}};
    for(size_t i=0;i<q.size();++i){
        auto a=q[i];if(a.d>=10)continue;int z=blank(a.b);
        for(int m=0;m<4;++m){int p=neighbor(z,m);if(p<0)continue;
            auto c=a;++c.d;++c.cost[c.b[p]];++c.axis[c.b[p]+(m<2?24:0)];std::swap(c.b[p],c.b[z]);
            if(seen.emplace(pack(c.b),c.d).second)q.push_back(c);}
    }
    return q;
}
std::vector<Item> read(const char* file){
    std::ifstream f(file);if(!f)throw std::logic_error("corpus");std::vector<Item> out;std::string l;
    while(std::getline(f,l)){if(l.empty()||l[0]=='#')continue;std::istringstream s(l);int id;Item a;if(!(s>>id>>a.d))throw std::logic_error("input");
        for(auto& t:a.b){int x;if(!(s>>x)||x<0||x>=25)throw std::logic_error("tile");t=uint8_t(x);}
        if(!solvable(a.b))throw std::logic_error("solvable");out.push_back(a);}
    return out;
}
std::vector<Item> uniform(){
    uint32_t state=0x93ba128d;auto rng=[&](){state^=state<<13;state^=state>>17;state^=state<<5;return state;};
    std::vector<Item> q;std::unordered_map<Key,int,Hash> seen;
    while(q.size()<1000){
        auto b=goal();for(int i=24;i>0;--i){uint64_t lim=(uint64_t(1)<<32)/(i+1)*(i+1);uint32_t r;do{r=rng();}while(r>=lim);std::swap(b[i],b[r%(i+1)]);}
        if(!solvable(b))std::swap(*std::find(b.begin(),b.end(),0),*std::find(b.begin(),b.end(),1));
        if(seen.emplace(pack(b),0).second)q.push_back({b,-1,{}});
    }
    return q;
}
// Independent small exhaustive allocation oracle, including forced
// infeasibility, overlapping groups, repeated demand and cap behavior.
void integer_audit(){
    using C=reverse_residual::IntegerCover;
    uint32_t state=0xaeb72d51;
    auto rng=[&](){state^=state<<13;state^=state>>17;state^=state<<5;return state;};
    unsigned checks=0;
    for(int trial=0;trial<2000;++trial){
        std::vector<C::Row> rows;
        for(unsigned i=0,n=1+rng()%8;i<n;++i)rows.push_back({1+rng()%63,int(1+rng()%3)});
        int budget=int(rng()%7);
        auto brute=[&](auto&& self,int t,int left,std::array<int,6>& x)->bool{
            if(t==6){for(auto r:rows){int sum=0;for(int i=0;i<6;++i)if(r.mask>>i&1)sum+=x[i];if(sum<r.demand)return false;}return true;}
            for(int n=0;n<=left;++n){x[t]=n;if(self(self,t+1,left-n,x))return true;}return false;
        };
        std::array<int,6> x{};bool exact=brute(brute,0,budget,x);
        C solver(rows);auto status=solver.check(budget,100000);
        if(status==C::Status::unknown||(status==C::Status::feasible)!=exact)throw std::logic_error("integer cover oracle");
        if(solver.check(budget,0)!=C::Status::unknown)throw std::logic_error("integer cap oracle");
        ++checks;
    }
    std::cerr<<"PASS "<<checks<<" exhaustive integer cover and cap checks\n";
    using A=reverse_residual::AxisIntegerCover;
    for(int trial=0;trial<2000;++trial){
        std::vector<A::Row> rows;
        auto lift=[](unsigned mask){return uint64_t(mask&7)|(uint64_t(mask>>3)<<24);};
        for(unsigned i=0,n=1+rng()%8;i<n;++i)rows.push_back({lift(1+rng()%63),int(1+rng()%3)});
        int budget=int(rng()%7);
        auto brute=[&](auto&& self,int t,int left,std::array<int,6>& x)->bool{
            if(t==6){for(auto r:rows){int sum=0;for(int i=0;i<6;++i)if(r.mask&lift(1u<<i))sum+=x[i];if(sum<r.demand)return false;}return true;}
            for(int n=0;n<=left;++n){x[t]=n;if(self(self,t+1,left-n,x))return true;}return false;
        };
        std::array<int,6> x{};bool exact=brute(brute,0,budget,x);
        A solver(rows);auto status=solver.check(budget,100000);
        if(status==A::Status::unknown||(status==A::Status::feasible)!=exact||solver.check(budget,0)!=A::Status::unknown)
            throw std::logic_error("axis cover oracle");
    }
    std::cerr<<"PASS 2000 exhaustive axis allocation and cap checks\n";
}
void run(const char* name,const std::vector<Item>& q,const Heuristic& h,const reverse_residual::Evaluator& e,bool witness){
    int64_t checksum=0;
    for(size_t i=0;i<q.size();++i){
        auto& a=q[i];auto t=Clock::now();int base=h(a.b);
        auto tb=Clock::now();auto scalar=reverse_corner::lower(a.b,h);auto ts=Clock::now();
        auto near=e.eval(a.b,false,witness?&a.cost:nullptr);auto tn=Clock::now();
        auto all=e.eval(a.b,true,witness?&a.cost:nullptr,witness?&a.axis:nullptr);auto ta=Clock::now();
        if(near.base!=base||all.base!=base||all.scalar!=std::max(base,scalar)||
            near.disjoint>all.disjoint||
            (a.d>=0&&(near.fractional>a.d||all.axis_inversion>a.d)))throw std::logic_error("bound audit");
        checksum+=all.axis_inversion;
        auto ns=[](auto x,auto y){return std::chrono::duration_cast<std::chrono::nanoseconds>(y-x).count();};
        std::cout<<name<<','<<i<<','<<a.d<<','<<base<<','<<all.scalar<<','<<near.group<<','<<near.disjoint<<','<<near.fractional<<','<<all.group<<','<<all.disjoint<<','<<all.fractional<<','<<all.integer<<','<<all.axis_integer<<','<<all.axis_inversion<<','<<all.axis_visits<<','<<all.axis_unknown<<','<<all.axis_ns<<','<<all.inv_visits<<','<<all.inv_unknown<<','<<all.inv_ns<<','<<all.integer_visits<<','<<all.integer_unknown<<','<<near.constraints<<','<<all.constraints<<','<<near.lookups<<','<<all.lookups<<','<<near.cover_visits<<','<<all.cover_visits<<','<<ns(t,tb)<<','<<ns(tb,ts)<<','<<ns(ts,tn)<<','<<ns(tn,ta)<<'\n';
    }
    std::cerr<<"PASS "<<name<<" "<<q.size()<<" states, checksum "<<checksum<<"\n";
}
int main(int argc,char** argv){try{
    if(argc!=2)throw std::invalid_argument("usage: audit DB");
    integer_audit();
    Heuristic h;h.pdbs.emplace_back("6666",argv[1],true,true,false,0,true);h.fast_lines=true;h.lazy_partitions=true;
    reverse_residual::Evaluator e(h.pdbs[0]);
    std::cout<<"suite,case,known,base,scalar,near_group,near_disjoint,near_fractional,all_group,all_disjoint,all_fractional,all_integer,axis_integer,axis_inversion,axis_visits,axis_unknown,axis_ns,inv_visits,inv_unknown,inv_ns,integer_visits,integer_unknown,near_constraints,all_constraints,near_lookups,all_lookups,near_cover_visits,all_cover_visits,base_ns,scalar_ns,near_ns,all_ns\n";
    run("bfs10",bfs(),h,e,true);
    run("korf50",read("benchmarks/korf50.txt"),h,e,false);
    run("own100",read("benchmarks/own_uniform100.txt"),h,e,false);
    run("uniform1000",uniform(),h,e,false);
    return 0;
}catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}}
