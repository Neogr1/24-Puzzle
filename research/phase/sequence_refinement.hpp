#pragma once
#include "puzzle.hpp"
#include <chrono>
#include <cmath>
#include <random>
#include <limits>
namespace p24::srs {
using Counts=std::array<int,4>;
using Clock=std::chrono::steady_clock;
inline int move_id(char c){auto i=std::find(LABEL,LABEL+4,c)-LABEL;return i==4?-1:int(i);}
inline Counts counts(const std::string& s){Counts a{};for(char c:s){int m=move_id(c);if(m<0)throw std::logic_error("bad move");++a[m];}return a;}
inline bool apply_walk(Board& b,const std::string& s){int z=blank(b);for(char c:s){int m=move_id(c);if(m<0)return false;int p=neighbor(z,m);if(p<0)return false;std::swap(b[z],b[p]);z=p;}return true;}
inline Counts directional_lower(const Board& b){
    Counts a{};for(int p=0;p<N;++p){int t=b[p];if(t==BLANK)continue;
        int dr=t/5-p/5,dc=t%5-p%5;
        a[0]+=std::max(0,dc);a[1]+=std::max(0,-dc);
        a[2]+=std::max(0,dr);a[3]+=std::max(0,-dr);
    }
    // Row conflicts force vertical detours; column conflicts horizontal.
    for(int axis=0;axis<2;++axis){
        int removals=0,inv=0;std::array<int,24> order{};int n=0;
        // In row-major order, horizontal moves leave inversions unchanged;
        // a vertical move crosses at most 4 nonblank tiles. Transpose for H.
        for(int i=0;i<N;++i){int p=axis?transpose(i):i,t=b[p];if(t!=BLANK)order[n++]=axis?transpose(t):t;}
        for(int i=0;i<n;++i)for(int j=i+1;j<n;++j)inv+=order[i]>order[j];
        for(int line=0;line<5;++line){
            int lis[5],len=0,k=0;
            for(int j=0;j<5;++j){int p=axis?j*5+line:line*5+j,t=b[p];if(t==BLANK||(axis?t%5:t/5)!=line)continue;
                int v=axis?t/5:t%5;auto it=std::lower_bound(lis,lis+len,v);if(it==lis+len)++len;*it=v;++k;}
            removals+=k-len;
        }
        int m=axis?0:2,md_axis=a[m]+a[m+1];
        int need=std::max(removals,std::max(0,((inv+3)/4-md_axis+1)/2));
        a[m]+=need;a[m+1]+=need;
    }
    return a;
}
inline bool feasible(const Counts& c,const Counts& lb){for(int i=0;i<4;++i)if(c[i]<lb[i])return false;return true;}
inline int energy(const Board& b){int mis=0;for(int i=0;i<N;++i)mis+=b[i]!=BLANK&&b[i]!=i;return 8*line_conflict(b)+mis;}
inline int evaluate(const Board& b,const std::string& p){auto c=b;if(!apply_walk(c,p))return -1;return energy(c);}
inline void mutate(std::string& s,std::mt19937_64& rng){
    size_t n=s.size();if(n<2)return;
    size_t a=rng()%n,b=rng()%n;if(a>b)std::swap(a,b);if(a==b)return;
    unsigned op=rng()%5;
    if(op==0){std::swap(s[a],s[b]);return;}
    // Mostly local windows, with occasional global swaps above.
    b=std::min(b,a+size_t(2+rng()%13));
    auto first=s.begin()+a,last=s.begin()+b+1;
    if(op==1)std::reverse(first,last);
    else if(op==2)std::rotate(first,first+1+rng()%(b-a),last);
    else if(op==3)std::shuffle(first,last,rng);
    else{
        Counts c{};for(auto i=first;i!=last;++i)++c[move_id(*i)];
        // A closed blank walk can be inverted without changing counts.
        if(c[0]==c[1]&&c[2]==c[3]){std::reverse(first,last);for(auto i=first;i!=last;++i)*i=LABEL[move_id(*i)^1];}
        else std::swap(s[a],s[b]);
    }
}
struct Stats{uint64_t deletes=0,legal_deletes=0,attempts=0,legal=0,accepted=0;int best_energy=-1;unsigned feasible_axes=0;};
inline std::string shorten(const Board& b,const std::string& seed,bool anneal,Clock::time_point deadline,uint64_t key,Stats& st){
    if(!replay(b,seed))throw std::logic_error("invalid seed");
    auto lb=directional_lower(b),cnt=counts(seed);
    if(!feasible(cnt,lb))throw std::logic_error("direction bound exceeds witness");
    struct Candidate{int e;std::string p;};
    std::array<std::vector<Candidate>,2> top;
    for(int axis=0;axis<2;++axis){
        auto target=cnt;--target[2*axis];--target[2*axis+1];if(!feasible(target,lb))continue;++st.feasible_axes;
        for(size_t i=0;i<seed.size();++i)for(size_t j=i+1;j<seed.size();++j){
            if(Clock::now()>=deadline)return seed;
            int m=move_id(seed[i]),k=move_id(seed[j]);if(m/2!=axis||k!=(m^1))continue;
            ++st.deletes;auto p=seed;p.erase(j,1);p.erase(i,1);
            int e=evaluate(b,p);if(e<0)continue;++st.legal_deletes;
            if(st.best_energy<0||e<st.best_energy)st.best_energy=e;
            if(e==0)return p;
            auto& v=top[axis];
            if(v.size()<16||e<v.back().e){
                if(std::any_of(v.begin(),v.end(),[&](const Candidate& x){return x.p==p;}))continue;
                v.push_back({e,std::move(p)});std::stable_sort(v.begin(),v.end(),[](auto& x,auto& y){return x.e<y.e;});
                if(v.size()>16)v.pop_back();
            }
        }
    }
    if(top[0].empty()&&top[1].empty())return seed;
    std::mt19937_64 rng(key);std::uniform_real_distribution<double> u(0,1);
    for(unsigned run=0;Clock::now()<deadline;++run){
        unsigned axis=run%2;if(top[axis].empty())axis^=1;
        const auto& v=top[axis];auto cur=v[(run/2)%v.size()];auto expected=counts(cur.p);
        for(unsigned i=0;i<2048&&Clock::now()<deadline;++i){
            auto p=cur.p;mutate(p,rng);++st.attempts;
            if(p==cur.p)continue;
            int e=evaluate(b,p);if(e<0)continue;++st.legal;
            if(st.best_energy<0||e<st.best_energy)st.best_energy=e;
            if(e==0){if(counts(p)!=expected||!replay(b,p))throw std::logic_error("invalid mutation");return p;}
            int delta=e-cur.e;double temp=24.*std::pow(.025,double(i)/2047.);
            if(delta<=0||(anneal&&u(rng)<std::exp(-double(delta)/temp))){cur={e,std::move(p)};++st.accepted;}
        }
        if(counts(cur.p)!=expected)throw std::logic_error("count mutation");
    }
    return seed;
}
}
