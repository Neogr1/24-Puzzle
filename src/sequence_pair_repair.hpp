#pragma once
#include "sequence_refinement.hpp"
#include <unordered_map>
namespace p24::srs {
struct Edit {size_t lo,hi;std::string path;};
struct PairStats{uint64_t visits=0,neutral=0,shorter=0,matches=0,overlap=0;bool completed=false;};
inline Board inverse_perm(const Board& p){Board q{};for(int i=0;i<N;++i)q[p[i]]=i;return q;}
// The original suffix maps position q to old_after[q] in the solved board.
// Thus this edit's final permutation is obtained without replaying the suffix.
inline Board delta_perm(const Board& old_after,const Board& changed_after){
    Board d{};for(int q=0;q<N;++q)d[old_after[q]]=changed_after[q];return d;
}
inline std::string combine(const std::string& seed,Edit a,Edit b){
    if(a.lo>b.lo)std::swap(a,b);
    if(a.hi>b.lo)throw std::logic_error("overlapping edits");
    auto p=seed;p.replace(b.lo,b.hi-b.lo,b.path);p.replace(a.lo,a.hi-a.lo,a.path);return p;
}
inline std::string pair_shorten(const Board& b,const std::string& seed,unsigned width,Clock::time_point deadline,PairStats& st){
    if(!replay(b,seed))throw std::logic_error("pair seed");
    std::vector<Board> states{b};
    for(char c:seed){auto next=states.back();if(!apply_walk(next,std::string(1,c)))throw std::logic_error("seed step");states.push_back(next);}
    auto lb=directional_lower(b),total=counts(seed);
    std::unordered_multimap<Key,Edit,Hash> neutral;
    std::string answer;
    bool stopped=false;
    // Enumerate same-length alternatives first, then 2-shorter alternatives.
    // Both have identical blank endpoints. Neutral edits preserve direction counts.
    for(int phase=0;phase<2&&!stopped;++phase){
        for(unsigned len=2;len<=width&&!stopped;++len)for(size_t lo=0;lo+len<=seed.size()&&!stopped;++lo){
            if(Clock::now()>=deadline){stopped=true;break;}
            size_t hi=lo+len;auto old=seed.substr(lo,len);auto old_counts=counts(old);
            auto c=states[lo];const int end=blank(states[hi]);
            std::string path;Counts used{};
            auto dfs=[&](auto&& self,int z,int prev,int left)->void{
                if(stopped)return;
                if((st.visits++&255u)==0&&Clock::now()>=deadline){stopped=true;return;}
                int dist=md(z,end);if(dist>left||(left-dist)%2)return;
                if(!left){
                    if(z!=end||path==old)return;
                    Counts diff{};for(int m=0;m<4;++m)diff[m]=old_counts[m]-used[m];
                    if(phase==0&&diff!=Counts{})return;
                    if(phase==1&&diff!=Counts{1,1,0,0}&&diff!=Counts{0,0,1,1})return;
                    if(phase==1){auto tc=total;for(int m=0;m<4;++m)tc[m]-=diff[m];if(!feasible(tc,lb))return;}
                    auto d=delta_perm(states[hi],c);Edit e{lo,hi,path};
                    if(phase==0){
                        ++st.neutral;
                        if(d!=goal())neutral.emplace(pack(d),std::move(e));
                    }else{
                        ++st.shorter;
                        if(d==goal()){answer=seed;answer.replace(lo,len,path);stopped=true;return;}
                        auto [it,last]=neutral.equal_range(pack(inverse_perm(d)));
                        for(;it!=last;++it){
                            ++st.matches;const auto& other=it->second;
                            if(!(hi<=other.lo||other.hi<=lo)){++st.overlap;continue;}
                            auto p=combine(seed,e,other);
                            if(!replay(b,p))throw std::logic_error("permutation composition failed");
                            answer=std::move(p);stopped=true;return;
                        }
                    }
                    return;
                }
                for(int m=0;m<4;++m){
                    if(prev>=0&&m==(prev^1))continue;
                    if(used[m]>=old_counts[m])continue;
                    int q=neighbor(z,m);if(q<0)continue;
                    ++used[m];path+=LABEL[m];std::swap(c[z],c[q]);
                    self(self,q,m,left-1);
                    std::swap(c[z],c[q]);path.pop_back();--used[m];
                    if(stopped)return;
                }
            };
            dfs(dfs,blank(c),-1,int(len)-2*phase);
        }
    }
    st.completed=!stopped||!answer.empty();
    // Empty answer is a valid solution only for a two-step detour.
    if(stopped&&answer.empty()&&seed.size()==2&&b==goal())return "";
    if(answer.empty())return seed;
    if(answer.size()+2!=seed.size()||!replay(b,answer)||!feasible(counts(answer),lb))throw std::logic_error("pair result");
    return answer;
}
}
