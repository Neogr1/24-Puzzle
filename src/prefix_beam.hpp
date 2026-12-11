#pragma once
#include "layer_beam.hpp"
#include <memory>
#include <cmath>
namespace p24 {
struct PrefixStats{uint64_t layers=0,switches=0,weight_updates=0,cut_updates=0,target_updates=0,restarts=0,root_layers=0,prefix_layers=0,prefix_improvements=0,tight_pruned=0;};
// A live beam arm keeps its current layer and all immutable parents across scheduling turns.
// Speculative gates never alter a certified lower bound.
class PrefixArm{
    using Node=RankedBeamNode;
    static constexpr uint32_t NONE=UINT32_MAX;
    Board root;std::string prefix;const Heuristic& h;IncrementalHeuristic inc;
    std::vector<Node> nodes,candidates;std::vector<uint32_t> slots;
    size_t width,begin=0,end=0;int depth=0;
    int weight=145,cut=30,limit=999,root_h=0,min_h=0;
    uint64_t visits=0,epochs=0;
    bool gated,adaptive,dead=false;
    double quality=0;
    uint64_t salt;
    static uint64_t mix(uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
public:
    PrefixArm(Board b,std::string p,const Heuristic& heuristic,size_t w,bool adapt,uint64_t seed):root(b),prefix(std::move(p)),h(heuristic),inc(h),width(w),gated(!prefix.empty()),adaptive(adapt),salt(seed){
        root_h=h(root);min_h=root_h;slots.resize(width*8,NONE);candidates.reserve(width*4);reset();
    }
    bool is_root()const{return prefix.empty();}
    uint64_t rounds()const{return visits;}
    double priority(uint64_t total)const{return quality+.32*std::sqrt(std::log(double(total+2))/double(visits+1));}
    bool feasible(int upper)const{return int(prefix.size())+root_h<upper;}
    void reset(){
        nodes.clear();int move=255;if(!prefix.empty())move=int(std::find(LABEL,LABEL+4,prefix.back())-LABEL);
        nodes.emplace_back(pack(root),NONE,unsigned(root_h),unsigned(blank(root)),unsigned(move));
        begin=0;end=1;depth=0;dead=false;min_h=root_h;++epochs;salt=mix(salt+epochs);
    }
    bool finished()const{return dead;}
    // Process one layer; retain the frontier for the next scheduling slice.
    void step(const Board& original,Clock::time_point deadline,std::string& best,bool& found,int lower,BeamStats& st,PrefixStats& ps){
        if(dead||Clock::now()>=deadline)return;
        ++visits;++ps.layers;++st.layers;
        if(is_root())++ps.root_layers;else ++ps.prefix_layers;
        const int prefix_len=int(prefix.size());
        int upper=found?int(best.size()):181;
        // Current incumbent is a verified global upper bound; try a tighter target on some adaptive epochs.
        int next_limit=found?upper-2:180;
        if(adaptive&&gated&&found&&epochs%3==0&&prefix_len+root_h<=next_limit-2)next_limit-=2;
        if(next_limit!=limit){limit=next_limit;++ps.target_updates;}
        if(prefix_len+root_h>limit){dead=true;return;}
        if(gated&&adaptive&&depth==0){int x=std::clamp((limit-prefix_len-2)*100/std::max(1,InversionPair::from(root).value()),100,202);if(x!=weight){weight=x;++ps.weight_updates;}}
        candidates.clear();std::fill(slots.begin(),slots.end(),NONE);
        uint64_t checks=0,rejected=0;int layer_min=999;bool improved=false;
        if(root==goal()&&prefix_len<upper){if(!replay(original,prefix))throw std::logic_error("prefix path");best=prefix;found=true;++st.improvements;++ps.prefix_improvements;dead=true;return;}
        for(size_t i=begin;i<end;++i){
            if((st.expanded&127)==0&&Clock::now()>=deadline)return;
            Node r=nodes[i];int g=prefix_len+depth;
            if(g+int(r.h())>limit)continue;
            Board b=unpack(r.key);inc.reset(b);++st.expanded;
            bool use_gate=gated&&found&&limit-g-1>cut;
            InversionPair id=use_gate?InversionPair::from(b):InversionPair{};
            int misplaced=0;for(int p=0;p<N;++p)misplaced+=b[p]!=BLANK&&b[p]!=p;
            for(int m=0;m<4;++m){
                int q=neighbor(int(r.z()),m);if(q<0)continue;++st.legal;
                if(r.move()!=255&&unsigned(m)==(r.move()^1)){++st.inverse;continue;}
                int z=int(r.z()),tile=b[q];Key k=moved_key(r.key,z,q,tile);
                size_t slot=Hash{}(k)&(slots.size()-1);
                while(slots[slot]!=NONE&&candidates[slots[slot]].key!=k)slot=(slot+1)&(slots.size()-1);
                if(slots[slot]!=NONE){++st.duplicate;continue;}
                if(use_gate){++checks;++st.id_gate_checks;if(weight*id.after(b,q,z).value()>100*(limit-g-1)){++rejected;++st.id_gate_pruned;continue;}}
                int lc=0;std::swap(b[z],b[q]);int v=inc.after(b,tile,q,z,&lc);std::swap(b[z],b[q]);
                // Separate speculative tighter cap from the actual incumbent bound.
                if(g+1+v>=upper){++st.bound;continue;}
                if(g+1+v>limit){++ps.tight_pruned;continue;}
                ++st.enqueued;++st.rank_evaluations;layer_min=std::min(layer_min,v);
                unsigned rank=beam_rank(inc.child_md(tile,q,z),lc,v,misplaced+int(tile==q)-int(tile==z),q);
                slots[slot]=uint32_t(candidates.size());candidates.emplace_back(k,uint32_t(i),unsigned(v),unsigned(q),unsigned(m),rank);
                if(v==0){
                    std::string p;for(uint32_t j=uint32_t(i);nodes[j].parent!=NONE;j=nodes[j].parent)p+=LABEL[nodes[j].move()];
                    std::reverse(p.begin(),p.end());p=prefix+p+LABEL[m];
                    if(!replay(original,p)||int(p.size())!=g+1||int(p.size())<lower)throw std::logic_error("prefix replay");
                    if(!found||p.size()<best.size()){best=std::move(p);found=true;upper=int(best.size());limit=upper-2;++st.improvements;if(gated)++ps.prefix_improvements;improved=true;}
                }
            }
            if(improved)break;
        }
        st.peak_records=std::max(st.peak_records,nodes.size()+candidates.size());
        if(improved){quality=1.5;dead=true;return;}
        if(adaptive&&gated&&checks){
            double ratio=double(rejected)/checks;int x=weight,c=cut;
            // Feedback is heuristic: target moderate rejection and avoid starving frontier.
            if(ratio>.65||candidates.size()<width/8){x-=3;c+=2;}else if(ratio<.15&&candidates.size()>width){x+=2;c-=1;}
            x=std::clamp(x,100,202);c=std::clamp(c,20,45);
            if(x!=weight){weight=x;++ps.weight_updates;}if(c!=cut){cut=c;++ps.cut_updates;}
        }
        if(candidates.empty()||prefix_len+depth+1>=limit){quality*=.5;dead=true;return;}
        min_h=std::min(min_h,layer_min);
        double progress=double(root_h-min_h)/std::max(1,root_h);
        double slack=double(limit-(prefix_len+depth+1+layer_min))/std::max(1,limit);
        quality=.65*progress+.35*std::clamp(slack,-1.,1.);
        auto less=[&](const Node& a,const Node& b){
            if(a.h()!=b.h())return a.h()<b.h();
            if(a.rank()!=b.rank())return a.rank()<b.rank();
            auto x=mix(a.key.lo^mix(a.key.hi^salt)),y=mix(b.key.lo^mix(b.key.hi^salt));if(x!=y)return x<y;
            return a.key.lo!=b.key.lo?a.key.lo<b.key.lo:a.key.hi<b.key.hi;
        };
        if(candidates.size()>width){std::nth_element(candidates.begin(),candidates.begin()+width,candidates.end(),less);st.dropped+=candidates.size()-width;candidates.resize(width);++st.rank_truncations;}
        begin=nodes.size();nodes.insert(nodes.end(),candidates.begin(),candidates.end());end=nodes.size();++depth;
    }
};
inline void prefix_portfolio(const Board& b,const Heuristic& h,bool adaptive,Clock::time_point deadline,std::string& best,bool& found,int lower,BeamStats& stats,PrefixStats& ps){
    // Obtain a legal seed first. The legacy cap is not taken from any known optimum.
    auto seed_end=std::min(deadline,Clock::now()+std::chrono::milliseconds(350));
    LayerBeam seed(b,h,stats,1);
    const std::array<size_t,4> widths{512,2048,8192,32768};
    for(unsigned i=0;Clock::now()<seed_end&&(!found||int(best.size())>lower);++i)seed.pass(widths[std::min<size_t>(i,3)],0x24c0ffeeULL+uint64_t(i)*0x9e3779b97f4a7c15ULL,seed_end,best,found,lower);
    if(found&&int(best.size())==lower)return;
    std::vector<std::unique_ptr<PrefixArm>> arms;
    arms.push_back(std::make_unique<PrefixArm>(b,"",h,8192,adaptive,1));
    int z=blank(b);for(int m=0;m<4;++m){int q=neighbor(z,m);if(q<0)continue;auto c=b;std::swap(c[z],c[q]);arms.push_back(std::make_unique<PrefixArm>(c,std::string(1,LABEL[m]),h,2048,adaptive,unsigned(m)+2));}
    uint64_t turn=0;size_t last=0;
    while(Clock::now()<deadline&&(!found||int(best.size())>lower)){
        int upper=found?int(best.size()):181;size_t idx=arms.size();double max_score=-1e9;
        for(size_t k=0;k<arms.size();++k){size_t j=(turn+k)%arms.size();auto& a=*arms[j];if(!a.feasible(upper))continue;
            if(adaptive&&turn%5==0&&j!=0&&arms[0]->feasible(upper))continue;
            double s=adaptive?a.priority(turn):0.;if(s>max_score){idx=j;max_score=s;}}
        if(idx==arms.size())break;
        auto& a=*arms[idx];if(a.finished()){a.reset();++ps.restarts;}
        if(idx!=last)++ps.switches;
        last=idx;
        a.step(b,deadline,best,found,lower,stats,ps);++turn;
    }
}
}
