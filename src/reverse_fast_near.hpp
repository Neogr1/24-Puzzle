#pragma once
#include "reverse_shift_residual.hpp"
namespace p24::reverse_residual {
// The bridge is a fixed permutation of positions for each blank cell,
// corner, and axis order. For reverse normalization, the position of
// normalized tile rot(p) is rot(c[p]); no inverse-board scan is needed.
class FastNear {
    struct Group {
        std::array<uint8_t,6> source{},labels{},penalty{};
    };
    struct Layout {
        std::array<Group,8> groups{};
        Board source{},rot{};
        std::array<Board,2> transform{};
        std::array<uint8_t,2> blank{};
        int cost=0;
    };
    struct Rows {
        std::array<Constraint,80> a{};size_t n=0;
        void add(uint32_t mask,int pairs){
            if(pairs<=0)return;
            for(size_t i=0;i<n;++i)if(a[i].mask==mask){a[i].pairs=std::max(a[i].pairs,pairs);return;}
            if(n==a.size())throw std::logic_error("fast cover rows");
            a[n++]={mask,pairs};
        }
    };
    const Pdb& pdb;
    std::array<std::vector<Layout>,25> layouts;
    std::array<Group,8> regular{};
    std::array<Board,25> distances{};
public:
    explicit FastNear(const Pdb& p):pdb(p){
        if(!p.zero_mode||p.groups!=partition("6666"))throw std::invalid_argument("fast cover 6666");
        for(int i=0;i<N;++i)for(int j=0;j<N;++j)distances[i][j]=uint8_t(md(i,j));
        for(int s=0;s<2;++s)for(int g=0;g<4;++g)for(int j=0;j<6;++j){
            int t=p.groups[g][j];regular[4*s+g].source[j]=uint8_t(s?transpose(t):t);
            regular[4*s+g].labels[j]=uint8_t(t);
        }
        for(int z=0;z<N;++z){
            int near=100;for(int corner:{0,4,20,24})near=std::min(near,md(z,corner));
            for(int corner:{0,4,20,24})if(md(z,corner)==near){
                Board prev{};bool have=false;
                for(bool horizontal_first:{true,false}){
                    Layout l;l.source=goal();l.cost=near;Board count{};
                    int at=z;
                    auto axis=[&](bool horizontal){
                        while((horizontal?at%5:at/5)!=(horizontal?corner%5:corner/5)){
                            int m=horizontal?(at%5<corner%5?1:0):(at/5<corner/5?3:2);
                            int q=neighbor(at,m);++count[l.source[q]];std::swap(l.source[at],l.source[q]);at=q;
                        }
                    };
                    axis(horizontal_first);axis(!horizontal_first);
                    if(have&&l.source==prev)continue;prev=l.source;have=true;
                    unsigned k=0;while(reverse_corner::rotate(corner,k)!=BLANK)++k;
                    Board inverse{};
                    for(int i=0;i<N;++i){
                        int r=reverse_corner::rotate(i,k);l.rot[i]=uint8_t(r);inverse[r]=uint8_t(i);
                        l.transform[0][i]=uint8_t(r);l.transform[1][i]=uint8_t(transpose(r));
                    }
                    l.blank[0]=l.rot[BLANK];l.blank[1]=uint8_t(transpose(l.rot[BLANK]));
                    for(int s=0;s<2;++s)for(int g=0;g<4;++g)for(int j=0;j<6;++j){
                        auto& a=l.groups[4*s+g];int label=p.groups[g][j];
                        int original=l.source[inverse[s?transpose(label):label]];
                        if(original==z)throw std::logic_error("fast cover blank group");
                        a.source[j]=uint8_t(original);a.labels[j]=uint8_t(label);a.penalty[j]=count[original];
                    }
                    layouts[z].push_back(l);
                }
            }
        }
    }
    Value eval(const Board& b,int target=INT_MAX)const{
        Value out;Rows rows;Board pos{},tile_md{};int md0=0;
        for(int i=0;i<N;++i){int t=b[i];pos[t]=uint8_t(i);if(t!=BLANK){tile_md[t]=distances[t][i];md0+=tile_md[t];}}
        int z=pos[BLANK];out.base=line_conflict(b);
        auto add=[&](uint32_t mask,int moves,int md_g){
            int pairs=std::max(0,(moves-md_g+1)/2);rows.add(mask,pairs);return md_g+2*pairs;
        };
        for(int s=0;s<2;++s){
            int sum=0;
            for(int g=0;g<4;++g){
                const auto& a=regular[4*s+g];U64 id=0;int d=0;uint32_t mask=0;
                for(int j=0;j<6;++j){
                    int t=a.source[j],at=pos[t];if(s)at=transpose(at);
                    id=(id<<5)|at;d+=tile_md[t];mask|=1u<<t;
                }
                int v=pdb.lookup(g,id,d,s?transpose(z):z);++out.lookups;sum+=add(mask,v,d);
            }
            out.base=std::max(out.base,sum);
        }
        out.scalar=out.group=out.base;
        auto finish=[&](){out.group=std::max(out.group,out.scalar);out.disjoint=out.fractional=out.group;return out;};
        if(out.base>=target)return finish();
        for(const auto& l:layouts[z]){
            int raw_max=0;
            for(int s=0;s<2;++s){
                int raw=0,corrected=0;
                for(int g=0;g<4;++g){
                    const auto& a=l.groups[4*s+g];U64 id=0;int d=0,penalty=0,md_g=0;uint32_t mask=0;
                    for(int j=0;j<6;++j){
                        int t=b[a.source[j]],at=l.transform[s][t];id=(id<<5)|at;
                        d+=distances[a.labels[j]][at];mask|=1u<<t;md_g+=tile_md[t];penalty+=a.penalty[j];
                    }
                    int v=pdb.lookup(g,id,d,l.blank[s]);++out.lookups;raw+=v;corrected+=add(mask,v-penalty,md_g);
                }
                raw_max=std::max(raw_max,raw);out.group=std::max(out.group,corrected);
            }
            // LC is invariant under simultaneous rotation and inverse
            // permutation, but construct the normalized board explicitly
            // to preserve the reference implementation exactly.
            Board rev{};for(int p=0;p<N;++p)rev[l.rot[b[l.source[p]]]]=l.rot[p];
            out.scalar=std::max(out.scalar,std::max(raw_max,line_conflict(rev))-l.cost);
            if(std::max(out.scalar,out.group)>=target)return finish();
        }
        out.group=std::max(out.group,out.scalar);
        std::vector<Constraint> sorted(rows.a.begin(),rows.a.begin()+rows.n);
        std::sort(sorted.begin(),sorted.end(),[](auto a,auto b){return a.pairs!=b.pairs?a.pairs>b.pairs:a.mask<b.mask;});
        out.constraints=sorted.size();
        out.disjoint=std::max(out.group,md0+2*packing(sorted,out.cover_visits));
        out.fractional=out.disjoint>=target?out.disjoint:std::max(out.disjoint,md0+2*fractional(sorted));
        return out;
    }
};
}
