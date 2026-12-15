#pragma once
#include <array>
#include <bit>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
namespace p24::reverse_residual {
// x[t] is the nonnegative integer number of detour pairs of original
// tile t. Each constraint requires sum_{t in mask} x[t] >= demand.
// Feasibility is monotone in the total budget. A cap is UNKNOWN, never
// INFEASIBLE. An infeasible relaxed model certifies a stronger lower bound.
struct AxisIntegerCover {
    struct Row{uint64_t mask;int demand;};
    enum class Status{infeasible,feasible,unknown};
    using Bits=std::array<uint64_t,8>;
    std::vector<Row> rows;
    std::vector<int> rem;
    std::array<std::vector<unsigned>,48> incidence;
    std::array<Bits,48> membership{};
    uint64_t visits=0,cap=0;
    explicit AxisIntegerCover(std::vector<Row> input):rows(std::move(input)){
        if(rows.size()>512)throw std::invalid_argument("too many detour constraints");
        std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a.demand!=b.demand?a.demand>b.demand:a.mask<b.mask;});
        for(unsigned i=0;i<rows.size();++i){
            auto r=rows[i];
            if(!r.mask||(r.mask>>48)||r.demand<=0)throw std::invalid_argument("detour constraint");
            rem.push_back(r.demand);
            for(uint64_t x=r.mask;x;x&=x-1){
                unsigned t=std::countr_zero(x);
                incidence[t].push_back(i);membership[t][i/64]|=uint64_t(1)<<(i%64);
            }
        }
    }
    static bool subset(const Bits& a,const Bits& b){
        for(int j=0;j<8;++j)if(a[j]&~b[j])return false;
        return true;
    }
    Status dfs(int budget){
        if(visits>=cap)return Status::unknown;
        ++visits;
        int maxd=0,total=0,greedy=0,chosen=-1;
        uint64_t used=0;Bits active{};
        for(unsigned i=0;i<rows.size();++i)if(rem[i]>0){
            active[i/64]|=uint64_t(1)<<(i%64);
            total+=rem[i];
            if(rem[i]>maxd||(rem[i]==maxd&&(chosen<0||std::popcount(rows[i].mask)<std::popcount(rows[chosen].mask)))){
                maxd=rem[i];chosen=int(i);
            }
            if(!(used&rows[i].mask)){greedy+=rem[i];used|=rows[i].mask;}
        }
        if(!total)return Status::feasible;
        if(std::max(maxd,greedy)>budget||budget<=0)return Status::infeasible;
        std::array<Bits,48> cover{};std::array<int,48> gain{};int maxgain=0;
        for(int t=0;t<48;++t){
            for(int j=0;j<8;++j){cover[t][j]=membership[t][j]&active[j];gain[t]+=std::popcount(cover[t][j]);}
            maxgain=std::max(maxgain,gain[t]);
        }
        if(maxgain==0||total>budget*maxgain)return Status::infeasible;
        // Any feasible completion must spend >=1 on a member of chosen.
        // Equal/superset coverage dominates a candidate because x has no
        // upper bounds and all demands are monotone.
        std::array<int,48> options{};int n=0;uint64_t members=rows[chosen].mask;
        for(uint64_t x=members;x;x&=x-1){
            int t=std::countr_zero(x);bool dominated=false;
            for(uint64_t y=members;y;y&=y-1){
                int u=std::countr_zero(y);if(u==t)continue;
                if(gain[u]<gain[t]||(gain[u]==gain[t]&&u>t))continue;
                if(subset(cover[t],cover[u])){dominated=true;break;}
            }
            if(!dominated)options[n++]=t;
        }
        std::sort(options.begin(),options.begin()+n,[&](int a,int b){return gain[a]!=gain[b]?gain[a]>gain[b]:a<b;});
        for(int i=0;i<n;++i){
            int t=options[i];
            // Allow negative remaining demand so decrement/undo is exact.
            for(unsigned j:incidence[t])--rem[j];
            auto s=dfs(budget-1);
            for(unsigned j:incidence[t])++rem[j];
            if(s!=Status::infeasible)return s;
        }
        return Status::infeasible;
    }
    Status check(int budget,uint64_t limit){
        visits=0;cap=limit;return dfs(budget);
    }
};
}
