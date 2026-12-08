#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <stdexcept>
#include <vector>
namespace p24fusion {
class FastFusion5 {
    struct Cover { uint8_t subset,parent,added; std::array<uint8_t,10> excluded{}; };
    std::vector<Cover> covers;
    static const auto& table(){
        static const auto t=[](){std::array<std::array<uint8_t,7776>,32> a{};
            for(int mask=0;mask<32;++mask)for(int code=0;code<7776;++code){
                int x=code,lis[5]{},k=0,n=0;
                for(int i=0;i<5;++i){int v=x%6;x/=6;if(!v||(mask>>(v-1)&1))continue;
                    int j=0;while(j<k&&lis[j]<v)++j;lis[j]=v;k+=j==k;++n;}
                a[mask][code]=uint8_t(2*(n-k));
            }return a;}();return t;
    }
public:
    void build(const std::vector<uint32_t>& masks){
        if(masks.size()!=8)throw std::invalid_argument("fusion requires eight patterns");
        for(int s=0;s<2;++s){uint32_t used=0;for(int j=0;j<4;++j){auto m=masks[s*4+j];if(std::popcount(m)!=6||(used&m)||(m>>24))throw std::invalid_argument("fusion requires disjoint six-tile groups");used|=m;}}
        covers.clear();for(unsigned s=1;s<256;++s){uint32_t used=0;bool ok=true;
            for(unsigned i=0;i<8;++i)if(s>>i&1){if(used&masks[i]){ok=false;break;}used|=masks[i];}
            if(!ok)continue;
            unsigned bit=std::countr_zero(s);Cover c{uint8_t(s),uint8_t(s&(s-1)),uint8_t(bit),{}};
            for(int l=0;l<5;++l){c.excluded[l]=uint8_t((used>>(5*l))&31);for(int j=0;j<5;++j)if(used>>(5*j+l)&1)c.excluded[l+5]|=uint8_t(1u<<j);}
            covers.push_back(c);
        }(void)table();
    }
    size_t size()const{return covers.size()+1;}
    int residual(const std::array<int,10>& codes,int lc,const std::array<int,8>& v)const{
        int best=std::max({lc,v[0]+v[1]+v[2]+v[3],v[4]+v[5]+v[6]+v[7]});
        const auto& t=table();std::array<int,10> active{};int n=0;
        if(lc)for(int i=0;i<10;++i)if(t[0][codes[i]])active[n++]=i;
        std::array<int,256> sums; sums[0]=0;
        for(const auto& c:covers){int s=sums[c.parent]+v[c.added];sums[c.subset]=s;
            if(s+lc<=best)continue;
            for(int i=0;i<n;++i){int l=active[i];s+=t[c.excluded[l]][codes[l]];}
            best=std::max(best,s);
        }return best;
    }
    struct Prepared {int best=0;unsigned n=0;std::array<uint8_t,256> winners{};};
    Prepared prepare(const std::array<int,10>& codes,int lc,const std::array<int,8>& v)const{
        Prepared p;p.best=std::max({lc,v[0]+v[1]+v[2]+v[3],v[4]+v[5]+v[6]+v[7]});
        if(lc==p.best)p.winners[p.n++]=255;
        const auto& t=table();std::array<int,10> active{};int n=0;
        if(lc)for(int i=0;i<10;++i)if(t[0][codes[i]])active[n++]=i;
        std::array<int,256> sums;sums[0]=0;
        for(unsigned i=0;i<covers.size();++i){const auto& c=covers[i];int s=sums[c.parent]+v[c.added];sums[c.subset]=s;
            if(s+lc<p.best)continue;
            for(int j=0;j<n;++j){int l=active[j];s+=t[c.excluded[l]][codes[l]];}
            if(s>p.best){p.best=s;p.n=0;}if(s==p.best)p.winners[p.n++]=uint8_t(i);
        }if(!p.n)throw std::logic_error("no maximizing cover");return p;
    }
    // Every fixed cover is consistent and has Manhattan parity. Nonwinners
    // start at least two lower and cannot exceed H(parent)-1 in the child.
    // A covered move leaves the complement's restricted conflict unchanged.
    template<class Delta> int child_delta(const Prepared& p,const std::array<int,10>& before,const std::array<int,10>& after,int md_delta,int g0,int g1,Delta get_delta)const{
        const auto& t=table();std::array<int,10> changed{};int n=0;
        for(int i=0;i<10;++i)if(before[i]!=after[i])changed[n++]=i;
        std::array<int,2> dr{999,999};
        auto get=[&](int side){if(dr[side]==999)dr[side]=get_delta(side);return dr[side];};
        for(unsigned j=0;j<p.n;++j){unsigned i=p.winners[j];int delta=md_delta;
            if(i!=255&&(covers[i].subset>>g0&1))delta+=get(0);
            else if(i!=255&&(covers[i].subset>>g1&1))delta+=get(1);
            else for(int k=0;k<n;++k){int l=changed[k],mask=i==255?0:covers[i].excluded[l];delta+=int(t[mask][after[l]])-int(t[mask][before[l]]);}
            if(delta==1)return 1;
            if(delta!=-1)throw std::logic_error("inconsistent fixed cover delta");
        }return -1;
    }
    template<class Board> static std::array<int,10> encode(const Board& b){
        constexpr int p[5]={1,6,36,216,1296};std::array<int,10> c{};
        for(int i=0;i<25;++i){int t=b[i];if(t==24)continue;if(t/5==i/5)c[i/5]+=(t%5+1)*p[i%5];if(t%5==i%5)c[5+i%5]+=(t/5+1)*p[i/5];}return c;
    }
    static int lc(const std::array<int,10>& codes){int n=0;for(int c:codes)n+=table()[0][c];return n;}
};
}
