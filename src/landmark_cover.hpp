#pragma once
#include "target_landmark_pdb.hpp"
#include "maximal_cover.hpp"
#include <optional>
#include <functional>
#include <map>

namespace p24 {
// Research bound: reuse a single exact zero-aware table under seven goal
// landmarks. Combine residuals only for pairwise disjoint actual tile masks.
class LandmarkCover {
    std::vector<TargetLandmarkPdb> landmarks;
    std::vector<uint32_t> masks;
    std::array<std::array<unsigned,8>,7> index{};
    std::vector<std::array<unsigned,4>> covers;
    static constexpr unsigned NONE=56;
    std::optional<MaximalResidualCover> maximal;
public:
    struct Values{int fixed=0,cover=0;std::array<int,7> individual{};};
    explicit LandmarkCover(const Pdb& p){
        const Board g=goal();
        landmarks.reserve(7);
        landmarks.emplace_back(p,g,false,3);
        landmarks.emplace_back(p,g,false,0);
        landmarks.emplace_back(p,g,true,0);
        landmarks.emplace_back(p,g,false,1);
        landmarks.emplace_back(p,g,false,2);
        landmarks.emplace_back(p,g,false,3,1);
        landmarks.emplace_back(p,g,false,3,2);
        std::map<uint32_t,unsigned> ids;
        for(unsigned i=0;i<landmarks.size();++i)for(int s=0;s<2;++s)for(size_t j=0;j<4;++j){
            auto m=landmarks[i].group_mask(s,j);
            if(std::popcount(m)!=6||(m&(1u<<BLANK)))throw std::logic_error("invalid landmark mask");
            auto [it,added]=ids.emplace(m,unsigned(masks.size()));
            if(added)masks.push_back(m);
            index[i][4*s+j]=it->second;
        }
        std::array<unsigned,4> row;row.fill(NONE);
        std::function<void(unsigned,unsigned,uint32_t)> build=[&](unsigned start,unsigned depth,uint32_t used){
            covers.push_back(row);
            if(depth==4)return;
            for(unsigned i=start;i<masks.size();++i)if(!(masks[i]&used)){
                row[depth]=i;build(i+1,depth+1,used|masks[i]);row[depth]=NONE;
            }
        };
        build(0,0,0);
        if(masks.size()!=24||covers.size()!=351)throw std::logic_error("landmark cover geometry mismatch");
        maximal.emplace(masks);if(maximal->size()!=148)throw std::logic_error("maximal geometry mismatch");
    }
    size_t groups()const{return masks.size();}
    size_t combinations()const{return covers.size();}
    Values evaluate(const Board& b)const{
        Values result;std::array<int,57> v{};const int md0=manhattan(b),lc=line_conflict(b);result.fixed=lc;
        for(unsigned i=0;i<landmarks.size();++i){
            auto r=landmarks[i].residuals(b);int a=0,c=0;
            for(unsigned j=0;j<8;++j){auto& x=v[index[i][j]];x=std::max(x,r[j]);if(j<4)a+=r[j];else c+=r[j];}
            result.individual[i]=std::max(lc,md0+std::max(a,c));
            result.fixed=std::max(result.fixed,result.individual[i]);
        }
        int best=0;for(const auto& c:covers)best=std::max(best,v[c[0]]+v[c[1]]+v[c[2]]+v[c[3]]);
        result.cover=std::max(lc,md0+best);
        return result;
    }
    // Early-out proof for strict incumbent improvement. Evaluate one landmark
    // at a time; no extra table or stored per-node state. The partial covers
    // also give valid bounds (unknown residuals are zero).
    bool proves_reference(const Board& b,int target)const{
        std::array<int,57> v{};const int md0=manhattan(b);
        if(md0>=target)return true;
        for(unsigned i=0;i<landmarks.size();++i){
            auto r=landmarks[i].residuals(b);
            for(unsigned j=0;j<8;++j){auto& x=v[index[i][j]];x=std::max(x,r[j]);}
            for(const auto& c:covers)if(md0+v[c[0]]+v[c[1]]+v[c[2]]+v[c[3]]>=target)return true;
        }
        return false;
    }
    bool proves(const Board& b,int target)const{
        Board pos{};std::array<int,N> distances{};int md0=0;
        for(int i=0;i<N;++i){int tile=b[i];pos[tile]=i;if(tile!=BLANK){distances[tile]=md(i,tile);md0+=distances[tile];}}
        if(md0>=target)return true;
        std::array<int,57> v{};
        for(unsigned i=0;i<landmarks.size();++i){
            auto r=landmarks[i].residuals_fast(pos,distances);bool changed=false;
            for(unsigned j=0;j<8;++j){auto& x=v[index[i][j]];if(r[j]>x){x=r[j];changed=true;}}
            if(changed&&maximal->reaches(v,target-md0))return true;
        }
        return false;
    }
    // Direct oracle for per-landmark lookup equivalence in audit only.
    void verify_fast(const Board& b)const{
        Board pos{};std::array<int,N> distances{};
        for(int i=0;i<N;++i){int tile=b[i];pos[tile]=i;if(tile!=BLANK)distances[tile]=md(i,tile);}
        for(const auto& l:landmarks)if(l.residuals(b)!=l.residuals_fast(pos,distances))throw std::logic_error("fast residual mismatch");
    }
};
}
