#pragma once
#include "sequence_refinement.hpp"
#include <unordered_set>
#include <unordered_map>
#include <optional>
namespace p24::srs {
struct TargetStats {uint64_t deletes=0,legal=0,candidates=0,windows=0,nodes=0,capped=0; int best_energy=-1; std::string residual="none";};
inline std::string board_text(const Board& b){std::string s;for(int i=0;i<N;++i){if(i)s+=' ';s+=std::to_string(b[i]);}return s;}
inline std::vector<Board> spine(const Board& b,const std::string& p){
    std::vector<Board> v{b};for(char c:p){auto n=v.back();if(!apply_walk(n,std::string(1,c)))throw std::logic_error("illegal spine");v.push_back(n);}return v;
}
inline std::vector<Board> reverse_spine(const std::string& p){
    std::vector<Board> v(p.size()+1);v.back()=goal();
    for(size_t i=p.size();i>0;--i){v[i-1]=v[i];if(!apply_walk(v[i-1],std::string(1,LABEL[move_id(p[i-1])^1])))throw std::logic_error("illegal reverse spine");}return v;
}
inline std::array<int,N> target_positions(const Board& t){std::array<int,N> a{};for(int i=0;i<N;++i)a[t[i]]=i;return a;}
inline int relative_md(const Board& b,const std::array<int,N>& t){int h=0;for(int i=0;i<N;++i)if(b[i]!=BLANK)h+=md(i,t[b[i]]);return h;}
inline int relative_lc(const Board& b,const std::array<int,N>& t){
    int h=relative_md(b,t);for(int axis=0;axis<2;++axis)for(int line=0;line<5;++line){
        int lis[5],len=0,n=0;for(int j=0;j<5;++j){int p=axis?j*5+line:line*5+j,v=b[p];if(v==BLANK)continue;
            int q=t[v];if((axis?q%5:q/5)!=line)continue;int x=axis?q/5:q%5;
            auto it=std::lower_bound(lis,lis+len,x);if(it==lis+len)++len;*it=x;++n;
        }h+=2*(n-len);
    }return h;
}
// Exact bounded DFS to an arbitrary target. Optional counts constrain the
// replacement to the original direction multiset. A cutoff is never a proof.
inline std::optional<std::string> targeted(Board b,const Board& target,int depth,
        std::optional<Counts> remaining,Clock::time_point deadline,TargetStats& st,uint64_t cap=60000){
    auto pos=target_positions(target);std::string path;uint64_t local=0;bool stopped=false;
    auto dfs=[&](auto&& self,int z,int prev,int left)->bool{
        if(local>=cap||((local&63)==0&&Clock::now()>=deadline)){stopped=true;return false;}
        ++local;++st.nodes;
        int h=relative_lc(b,pos);if(h>left||((left-h)&1))return false;
        if(!left)return b==target;
        if(md(z,pos[BLANK])>left)return false;
        for(int m=0;m<4;++m){
            if(prev>=0&&m==(prev^1))continue;
            if(remaining&&(*remaining)[m]<=0)continue;
            int q=neighbor(z,m);if(q<0)continue;
            if(remaining)--(*remaining)[m];
            std::swap(b[z],b[q]);path+=LABEL[m];
            bool ok=self(self,q,m,left-1);
            std::swap(b[z],b[q]);if(remaining)++(*remaining)[m];
            if(ok)return true;
            path.pop_back();if(stopped)return false;
        }return false;
    };
    if(dfs(dfs,blank(b),-1,depth))return path;
    if(stopped)++st.capped;
    return std::nullopt;
}
// Meet at exactly k moves from the target. Reverse entries retain the
// complete board key and the forward-direction counts of the suffix.
// Both halves use an admissible arbitrary-target LC bound. No proof on cutoff.
inline std::optional<std::string> targeted_bidir(Board b,const Board& target,int depth,
        std::optional<Counts> remaining,Clock::time_point deadline,TargetStats& st,uint64_t cap=60000){
    if(depth<2)return targeted(b,target,depth,remaining,deadline,st,cap);
    const int k=std::min(5,depth/2);
    const auto startpos=target_positions(b),endpos=target_positions(target);
    struct Tail{Counts cnt;std::string path;};
    std::unordered_multimap<Key,Tail,Hash> tails;
    Board r=target;Counts suffix{};std::string back,path;uint64_t local=0;bool stopped=false;
    auto tick=[&](){
        if(local>=cap||((local&63)==0&&Clock::now()>=deadline)){stopped=true;return false;}
        ++local;++st.nodes;return true;
    };
    auto reverse=[&](auto&& self,int z,int prev,int used)->void{
        if(!tick())return;
        int h=relative_lc(r,startpos),left=depth-used;
        if(h>left||((left-h)&1))return;
        if(used==k){
            std::string tail(back.rbegin(),back.rend());
            tails.emplace(pack(r),Tail{suffix,std::move(tail)});return;
        }
        for(int m=0;m<4&&!stopped;++m){
            if(prev>=0&&m==(prev^1))continue;
            int fm=m^1,q=neighbor(z,m);if(q<0||(remaining&&suffix[fm]>=(*remaining)[fm]))continue;
            ++suffix[fm];back+=LABEL[fm];std::swap(r[z],r[q]);
            self(self,q,m,used+1);
            std::swap(r[z],r[q]);back.pop_back();--suffix[fm];
        }
    };
    reverse(reverse,blank(r),-1,0);
    if(stopped){++st.capped;return std::nullopt;}
    if(tails.empty())return std::nullopt;
    auto forward=[&](auto&& self,int z,int prev,int left)->bool{
        if(!tick())return false;
        if(left==k){
            auto [it,last]=tails.equal_range(pack(b));
            for(;it!=last;++it){
                if(remaining&&it->second.cnt!=*remaining)continue;
                path+=it->second.path;return true;
            }return false;
        }
        int h=relative_lc(b,endpos);if(h>left||((left-h)&1)||md(z,endpos[BLANK])>left)return false;
        for(int m=0;m<4;++m){
            if(prev>=0&&m==(prev^1))continue;
            if(remaining&&(*remaining)[m]<=0)continue;
            int q=neighbor(z,m);if(q<0)continue;
            if(remaining)--(*remaining)[m];
            std::swap(b[z],b[q]);path+=LABEL[m];
            bool ok=self(self,q,m,left-1);
            std::swap(b[z],b[q]);if(remaining)++(*remaining)[m];
            if(ok)return true;
            path.pop_back();if(stopped)return false;
        }return false;
    };
    if(forward(forward,blank(b),-1,depth))return path;
    if(stopped)++st.capped;
    return std::nullopt;
}
inline std::optional<std::string> repair_window(Board b,const Board& t,int depth,
    std::optional<Counts> c,Clock::time_point deadline,TargetStats& st,uint64_t cap,bool bidir){
    return bidir&&depth>=10?targeted_bidir(b,t,depth,c,deadline,st,cap):targeted(b,t,depth,c,deadline,st,cap);
}

struct Window {size_t lo,hi;int slack;};
inline std::vector<Window> windows(const std::vector<Board>& f,const std::vector<Board>& r,unsigned maxlen,bool shorten){
    std::vector<Window> out;
    for(size_t lo=0;lo+2<f.size();++lo)for(size_t hi=lo+2;hi<f.size()&&hi-lo<=maxlen;++hi){
        if(blank(f[hi])!=blank(r[hi]))throw std::logic_error("blank disagreement");
        int len=int(hi-lo)-(shorten?2:0),h=relative_lc(f[lo],target_positions(r[hi]));
        if(h<=len&&!((len-h)&1))out.push_back({lo,hi,len-h});
    }
    std::sort(out.begin(),out.end(),[](auto a,auto b){
        if(a.hi-a.lo!=b.hi-b.lo)return a.hi-a.lo>b.hi-b.lo;
        if(a.slack!=b.slack)return a.slack<b.slack;
        return a.lo<b.lo;
    });return out;
}
inline std::string subpath_exact(const Board& b,const std::string& seed,Clock::time_point deadline,TargetStats& st,bool bidir=false){
    auto f=spine(b,seed);if(f.back()!=goal())throw std::logic_error("seed");
    for(auto w:windows(f,f,44,true)){
        if(Clock::now()>=deadline)break;
        ++st.windows;
        auto alt=repair_window(f[w.lo],f[w.hi],int(w.hi-w.lo)-2,std::nullopt,deadline,st,60000,bidir);
        if(alt){auto p=seed;p.replace(w.lo,w.hi-w.lo,*alt);if(!replay(b,p)||p.size()+2!=seed.size())throw std::logic_error("subpath result");return p;}
    }return seed;
}
inline std::string residual_repair(const Board& b,const std::string& seed,Clock::time_point deadline,TargetStats& st,bool bidir=false){
    if(!replay(b,seed))throw std::logic_error("seed");
    auto lb=directional_lower(b),c=counts(seed);
    struct Candidate {int e;std::string path;Board residual;};
    std::vector<Candidate> candidates;
    for(size_t i=0;i<seed.size();++i)for(size_t j=i+1;j<seed.size();++j){
        if(Clock::now()>=deadline)return seed;
        int m=move_id(seed[i]);if(move_id(seed[j])!=(m^1))continue;
        auto cnt=c;--cnt[m];--cnt[m^1];if(!feasible(cnt,lb))continue;
        ++st.deletes;auto p=seed;p.erase(j,1);p.erase(i,1);Board r=b;
        if(!apply_walk(r,p))continue;
        ++st.legal;int e=energy(r);
        if(st.best_energy<0||e<st.best_energy){st.best_energy=e;st.residual=board_text(r);}
        if(r==goal())return p;
        candidates.push_back({e,std::move(p),r});
    }
    std::stable_sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.e<b.e;});
    // At most 64 candidates, at most four per residual permutation.
    // Distinct paths ending at the same residual can have different repair windows.
    std::unordered_map<Key,unsigned,Hash> seen;
    struct Prepared {std::string p;std::vector<Board> f,r;std::vector<Window> w;};
    std::vector<Prepared> v;
    for(auto& x:candidates){
        if(v.size()>=64||Clock::now()>=deadline)break;
        if(seen[pack(x.residual)]++>=4)continue;
        if(std::any_of(v.begin(),v.end(),[&](auto& y){return y.p==x.path;}))continue;
        auto f=spine(b,x.path),r=reverse_spine(x.path);auto w=windows(f,r,32,false);
        v.push_back({std::move(x.path),std::move(f),std::move(r),std::move(w)});
    }
    st.candidates=v.size();
    // Round-robin windows so one candidate cannot monopolize the budget.
    for(size_t i=0;Clock::now()<deadline;++i){
        bool any=false;
        for(auto& x:v){
            if(i>=x.w.size()||Clock::now()>=deadline)continue;
            any=true;auto w=x.w[i];++st.windows;
            auto cnt=counts(x.p.substr(w.lo,w.hi-w.lo));
            auto alt=repair_window(x.f[w.lo],x.r[w.hi],int(w.hi-w.lo),cnt,deadline,st,30000,bidir);
            if(alt){auto p=x.p;p.replace(w.lo,w.hi-w.lo,*alt);
                if(!replay(b,p)||p.size()+2!=seed.size()||counts(p)!=counts(x.p))throw std::logic_error("residual result");return p;}
        }if(!any)break;
    }return seed;
}
}
