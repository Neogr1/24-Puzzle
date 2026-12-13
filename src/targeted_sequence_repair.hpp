#pragma once
#include "sequence_refinement.hpp"
#include <unordered_set>
#include <unordered_map>
#include <optional>
namespace p24::srs {
struct TargetStats {uint64_t deletes=0,legal=0,candidates=0,windows=0,nodes=0,capped=0,cache_hits=0,cache_writes=0,axis_prunes=0; int best_energy=-1; std::string residual="none";};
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
// LC for one target-relative row (axis=0) or column (axis=1).
inline int relative_line(const Board& b,const std::array<int,N>& t,int axis,int line){
    int lis[5],len=0,n=0;
    for(int j=0;j<5;++j){
        int p=axis?j*5+line:line*5+j,v=b[p];if(v==BLANK)continue;
        int q=t[v];if((axis?q%5:q/5)!=line)continue;
        int x=axis?q/5:q%5;auto it=std::lower_bound(lis,lis+len,x);
        if(it==lis+len)++len;*it=x;++n;
    }
    return 2*(n-len);
}
// A horizontal blank swap preserves the nonblank order in its row;
// only the two columns can change conflict. Vertical is symmetric.
// The board is swapped in place; caller restores after recursion.
inline int relative_move(Board& b,const std::array<int,N>& t,int z,int q,int h){
    int v=b[q],axis=(z/5==q/5)?1:0;
    int a=axis?z%5:z/5,c=axis?q%5:q/5;
    h+=md(z,t[v])-md(q,t[v]);
    h-=relative_line(b,t,axis,a)+relative_line(b,t,axis,c);
    std::swap(b[z],b[q]);
    h+=relative_line(b,t,axis,a)+relative_line(b,t,axis,c);
    return h;
}

// Horizontal move lower bound: tile horizontal MD plus column LIS conflicts.
// Vertical lower bound is relative_lc - horizontal. A vertical move cannot
// change the horizontal bound (and conversely for the vertical bound).
inline int horizontal_lower(const Board& b,const std::array<int,N>& pos){
    int h=0;for(int i=0;i<N;++i)if(b[i]!=BLANK)h+=std::abs(i%5-pos[b[i]]%5);
    for(int col=0;col<5;++col)h+=relative_line(b,pos,1,col);
    return h;
}
// Query-local exact failure cache shared between windows of one repair call.
// Canonicalize tile identities by target position, retaining the blank and
// its target coordinate. Geometry and directional labels are unchanged.
struct RepairKey{
    Key board;uint32_t budget;bool operator==(const RepairKey&)const=default;
};
struct RepairHash{
    size_t operator()(const RepairKey& k)const{return Hash{}(k.board)^std::rotl(Hash{}(Key{U64(k.budget),0}),13);}
};
using SearchMemo=std::unordered_set<RepairKey,RepairHash>;
inline RepairKey repair_key(const Board& b,const std::array<int,N>& pos,int depth,const std::optional<Counts>& rem){
    Board canonical{};int goal_blank=pos[BLANK];
    for(int i=0;i<N;++i){
        int v=b[i],p=pos[v];canonical[i]=uint8_t(v==BLANK?BLANK:(p==BLANK?goal_blank:p));
    }
    if(depth<0||depth>63)throw std::logic_error("repair key depth");
    // 5 bits blank position, 6 bits depth, 1 constrained bit, 4*5 bits counts.
    // Counts up to 31 are sufficient for constrained windows of <=32
    // only when each count <=31; use a noncacheable sentinel for larger counts.
    uint32_t budget=uint32_t(goal_blank)|(uint32_t(depth)<<5);
    if(rem){budget|=1u<<11;for(int m=0;m<4;++m){
        if((*rem)[m]<0||(*rem)[m]>31)throw std::logic_error("repair key count");
        budget|=uint32_t((*rem)[m])<<(12+5*m);
    }}
    return {pack(canonical),budget};
}
inline bool cacheable(const std::optional<Counts>& rem){
    return !rem||std::all_of(rem->begin(),rem->end(),[](int n){return n>=0&&n<=31;});
}

// Exact bounded DFS to an arbitrary target. Optional counts constrain the
// replacement to the original direction multiset. A cutoff is never a proof.
inline std::optional<std::string> targeted(Board b,const Board& target,int depth,
        std::optional<Counts> remaining,Clock::time_point deadline,TargetStats& st,uint64_t cap=60000,bool incremental=false,bool axis_bound=false,SearchMemo* memo=nullptr){
    auto pos=target_positions(target);std::string path;uint64_t local=0;bool stopped=false;
    if(axis_bound&&!incremental)throw std::logic_error("axis requires incremental");
    std::optional<RepairKey> key;
    if(memo&&cacheable(remaining)){key=repair_key(b,pos,depth,remaining);if(memo->contains(*key)){++st.cache_hits;return std::nullopt;}}
    auto dfs=[&](auto&& self,int z,int prev,int left,int h,int hh)->bool{
        if(local>=cap||((local&63)==0&&Clock::now()>=deadline)){stopped=true;return false;}
        ++local;++st.nodes;
        if(!incremental)h=relative_lc(b,pos);if(h>left||((left-h)&1))return false;
        if(axis_bound&&remaining&&(hh>(*remaining)[0]+(*remaining)[1]||h-hh>(*remaining)[2]+(*remaining)[3])){++st.axis_prunes;return false;}
        if(!left)return b==target;
        if(md(z,pos[BLANK])>left)return false;
        for(int m=0;m<4;++m){
            if(prev>=0&&m==(prev^1))continue;
            if(remaining&&(*remaining)[m]<=0)continue;
            int q=neighbor(z,m);if(q<0)continue;
            if(remaining)--(*remaining)[m];
            int child_h=0;
            if(incremental)child_h=relative_move(b,pos,z,q,h);else std::swap(b[z],b[q]);
            path+=LABEL[m];
            int child_hh=hh+(axis_bound&&m<2?child_h-h:0);
            bool ok=self(self,q,m,left-1,child_h,child_hh);
            std::swap(b[z],b[q]);if(remaining)++(*remaining)[m];
            if(ok)return true;
            path.pop_back();if(stopped)return false;
        }return false;
    };
    if(dfs(dfs,blank(b),-1,depth,incremental?relative_lc(b,pos):0,axis_bound?horizontal_lower(b,pos):0))return path;
    if(stopped)++st.capped;
    else if(key&&memo->size()<65536){if(memo->insert(*key).second)++st.cache_writes;}
    return std::nullopt;
}
struct Window {size_t lo,hi;int slack;};
inline std::vector<Window> windows(const std::vector<Board>& f,const std::vector<Board>& r,unsigned maxlen,bool shorten,unsigned minlen=2){
    std::vector<Window> out;
    for(size_t lo=0;lo+2<f.size();++lo)for(size_t hi=lo+minlen;hi<f.size()&&hi-lo<=maxlen;++hi){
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
inline std::string subpath_exact(const Board& b,const std::string& seed,Clock::time_point deadline,TargetStats& st,bool incremental=false,bool cached=false,unsigned maxlen=44,unsigned minlen=2,uint64_t cap=60000){
    SearchMemo memo;
    auto f=spine(b,seed);if(f.back()!=goal())throw std::logic_error("seed");
    for(auto w:windows(f,f,maxlen,true,minlen)){
        if(Clock::now()>=deadline)break;
        ++st.windows;
        auto alt=targeted(f[w.lo],f[w.hi],int(w.hi-w.lo)-2,std::nullopt,deadline,st,cap,incremental,false,cached?&memo:nullptr);
        if(alt){auto p=seed;p.replace(w.lo,w.hi-w.lo,*alt);if(!replay(b,p)||p.size()+2!=seed.size())throw std::logic_error("subpath result");return p;}
    }return seed;
}
inline std::string residual_repair(const Board& b,const std::string& seed,Clock::time_point deadline,TargetStats& st,bool incremental=false,bool cached=false,bool axis_bound=false,unsigned maxlen=32,unsigned maxcandidates=64,unsigned per_residual=4,uint64_t cap=30000,bool relaxed=false){
    SearchMemo memo;
    if(!replay(b,seed))throw std::logic_error("seed");
    auto lb=directional_lower(b),c=counts(seed);
    struct Candidate {int e;std::string path;Board residual;};
    std::vector<Candidate> candidates;
    for(size_t i=0;i<seed.size();++i)for(size_t j=i+1;j<seed.size();++j){
        if(Clock::now()>=deadline)return seed;
        int m=move_id(seed[i]);if(move_id(seed[j])!=(m^1))continue;
        auto cnt=c;--cnt[m];--cnt[m^1];if(!relaxed&&!feasible(cnt,lb))continue;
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
        if(v.size()>=maxcandidates||Clock::now()>=deadline)break;
        if(seen[pack(x.residual)]++>=per_residual)continue;
        if(std::any_of(v.begin(),v.end(),[&](auto& y){return y.p==x.path;}))continue;
        auto f=spine(b,x.path),r=reverse_spine(x.path);auto w=windows(f,r,maxlen,false);
        v.push_back({std::move(x.path),std::move(f),std::move(r),std::move(w)});
    }
    st.candidates+=v.size();
    // Round-robin windows so one candidate cannot monopolize the budget.
    for(size_t i=0;Clock::now()<deadline;++i){
        bool any=false;
        for(auto& x:v){
            if(i>=x.w.size()||Clock::now()>=deadline)continue;
            any=true;auto w=x.w[i];++st.windows;
            std::optional<Counts> cnt;
            if(!relaxed)cnt=counts(x.p.substr(w.lo,w.hi-w.lo));
            auto alt=targeted(x.f[w.lo],x.r[w.hi],int(w.hi-w.lo),cnt,deadline,st,cap,incremental,axis_bound&&!relaxed,cached?&memo:nullptr);
            if(alt){auto p=x.p;p.replace(w.lo,w.hi-w.lo,*alt);
                if(!replay(b,p)||p.size()+2!=seed.size()||(!relaxed&&counts(p)!=counts(x.p)))throw std::logic_error("residual result");return p;}
        }if(!any)break;
    }return seed;
}

// Preserve cheap successful windows before allocating the remaining budget
// to wider windows. The first phase has a cap so it cannot monopolize a case.
inline std::string progressive_subpath(const Board& b,const std::string& seed,Clock::time_point deadline,TargetStats& st){
    auto p=subpath_exact(b,seed,std::min(deadline,Clock::now()+std::chrono::milliseconds(160)),st,true,false);
    if(p!=seed||Clock::now()>=deadline)return p;
    return subpath_exact(b,seed,deadline,st,true,false,60,45,180000);
}
inline std::string progressive_residual(const Board& b,const std::string& seed,Clock::time_point deadline,TargetStats& st){
    auto p=residual_repair(b,seed,std::min(deadline,Clock::now()+std::chrono::milliseconds(120)),st,true,true,true);
    if(p!=seed||Clock::now()>=deadline)return p;
    // Revisit shorter windows for extra deletion candidates too.
    return residual_repair(b,seed,deadline,st,true,true,true,48,128,8,120000);
}
inline std::string repair_portfolio(const Board& b,const std::string& seed,Clock::time_point deadline,TargetStats& st){
    auto p=subpath_exact(b,seed,std::min(deadline,Clock::now()+std::chrono::milliseconds(150)),st,true,false);
    if(Clock::now()<deadline)p=residual_repair(b,p,std::min(deadline,Clock::now()+std::chrono::milliseconds(150)),st,true,true,true);
    if(Clock::now()<deadline)p=subpath_exact(b,p,std::min(deadline,Clock::now()+std::chrono::milliseconds(100)),st,true,false,60,45,180000);
    if(Clock::now()<deadline)p=residual_repair(b,p,deadline,st,true,true,true,48,128,8,120000);
    if(!replay(b,p)||p.size()>seed.size()||(seed.size()-p.size())%2)throw std::logic_error("portfolio result");
    return p;
}

// The delete pair proposes a shorter walk, not a mandatory global multiset.
// A repaired window may exchange horizontal and vertical move pairs while
// keeping its endpoints and length. Exact replay still certifies feasibility.
inline std::string relaxed_progressive(const Board& b,const std::string& seed,Clock::time_point deadline,TargetStats& st){
    auto p=residual_repair(b,seed,std::min(deadline,Clock::now()+std::chrono::milliseconds(120)),st,true,true,true);
    if(p!=seed||Clock::now()>=deadline)return p;
    return residual_repair(b,seed,deadline,st,true,true,false,48,128,8,120000,true);
}
inline std::string relaxed_portfolio(const Board& b,const std::string& seed,Clock::time_point deadline,TargetStats& st){
    auto p=subpath_exact(b,seed,std::min(deadline,Clock::now()+std::chrono::milliseconds(150)),st,true,false);
    if(Clock::now()<deadline)p=residual_repair(b,p,std::min(deadline,Clock::now()+std::chrono::milliseconds(150)),st,true,true,true);
    if(Clock::now()<deadline)p=subpath_exact(b,p,std::min(deadline,Clock::now()+std::chrono::milliseconds(100)),st,true,false,60,45,180000);
    if(Clock::now()<deadline)p=residual_repair(b,p,deadline,st,true,true,false,48,128,8,120000,true);
    if(!replay(b,p)||p.size()>seed.size()||(seed.size()-p.size())%2)throw std::logic_error("relaxed portfolio result");
    return p;
}
}
