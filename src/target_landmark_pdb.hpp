#pragma once
#include "pdb.hpp"
#include <cstdlib>

namespace p24 {
// Arbitrary-target lower bound from a fixed-goal exact zero-aware PDB.
// Reflect to the nearest corner, walk the target blank to that corner,
// relabel real tiles by their positions in the resulting landmark.
// For each disjoint group use |D_g(s,L)-D_g(t,L)| (triangle inequality)
// and the original target Manhattan cost for that group. No new PDB files.
class TargetLandmarkPdb {
    const Pdb& pdb;
    Board target_pos{},coord{},label{},tile_for_label{};
    std::array<std::array<int,4>,2> target_value{};
    int shift_distance=0;
    std::array<std::array<uint8_t,N>,2> mapped{};
    std::array<std::array<std::array<uint8_t,N>,N>,2> mapped_md{};
    std::array<std::array<uint8_t,6>,8> real_tiles{};
    Board positions(const Board& b,int s)const{
        Board p{};
        for(int i=0;i<N;++i){
            int x=label[b[i]],j=coord[i];
            p[s?transpose(x):x]=s?transpose(j):j;
        }
        return p;
    }
    int value(const Board& pos,size_t g)const{
        U64 id=0;int distance=0;
        for(int x:pdb.groups[g]){id=(id<<5)|pos[x];distance+=md(x,pos[x]);}
        return pdb.lookup(g,id,distance,pos[BLANK]);
    }
public:
    TargetLandmarkPdb(const Pdb& p,const Board& target,bool vertical_first=false,int corner=-1,int loop=0):pdb(p){
        if(!valid(target)||!p.zero_mode||p.groups!=partition("6666"))
            throw std::invalid_argument("target landmark requires exact zero-aware 6666");
        if(corner < -1 || corner > 3 || loop < 0 || loop > 2)throw std::invalid_argument("invalid landmark choice");
        int z=blank(target);bool flip_r=corner<0?z/5<2:(corner&2)==0,flip_c=corner<0?z%5<2:(corner&1)==0;
        Board landmark{};
        for(int i=0;i<N;++i){
            int j=5*(flip_r?4-i/5:i/5)+(flip_c?4-i%5:i%5);
            coord[i]=j;landmark[j]=target[i];target_pos[target[i]]=i;
        }
        z=blank(landmark);shift_distance=md(z,BLANK);
        auto advance=[&](int m){int q=neighbor(z,m);if(q<0)throw std::logic_error("bad landmark step");std::swap(landmark[z],landmark[q]);z=q;};
        if(vertical_first){while(z/5<4)advance(3);while(z%5<4)advance(1);}
        else{while(z%5<4)advance(1);while(z/5<4)advance(3);}
        if(z!=BLANK||shift_distance>8)throw std::logic_error("bad landmark");
        if(loop){for(int m:loop==1?std::array<int,4>{0,2,1,3}:std::array<int,4>{2,0,3,1})advance(m);shift_distance+=4;}
        for(int i=0;i<N;++i){label[landmark[i]]=i;tile_for_label[i]=landmark[i];}
        for(int s=0;s<2;++s){
            for(int i=0;i<N;++i){mapped[s][i]=s?transpose(coord[i]):coord[i];}
            for(int tile=0;tile<N;++tile)for(int i=0;i<N;++i)mapped_md[s][tile][i]=md(s?transpose(label[tile]):label[tile],mapped[s][i]);
            for(size_t g=0;g<4;++g)for(size_t j=0;j<6;++j){int x=pdb.groups[g][j];real_tiles[4*s+g][j]=tile_for_label[s?transpose(x):x];}
            auto ps=positions(target,s);int sum=0;
            for(size_t g=0;g<4;++g){target_value[s][g]=value(ps,g);sum+=target_value[s][g];}
            if(sum>shift_distance||(!loop&&sum!=shift_distance))throw std::logic_error("landmark distance mismatch");
        }
    }
    int shift()const{return shift_distance;}
    uint32_t group_mask(int s,size_t g)const{
        uint32_t mask=0;for(int x:pdb.groups[g])mask|=1u<<tile_for_label[s?transpose(x):x];return mask;
    }
    // Individual residuals above true-target MD, aligned with group_mask.
    // Every residual is a lower bound on that group's extra move cost.
    std::array<int,8> residuals(const Board& b)const{
        std::array<int,8> out{};Board current{};for(int i=0;i<N;++i)current[b[i]]=i;
        for(int s=0;s<2;++s){auto ps=positions(b,s);for(size_t g=0;g<4;++g){
            int m=0;for(int x:pdb.groups[g]){int tile=tile_for_label[s?transpose(x):x];m+=md(current[tile],target_pos[tile]);}
            out[4*s+g]=std::max(0,std::abs(value(ps,g)-target_value[s][g])-m);
        }}return out;
    }
    // Precomputed transform; caller shares inverse positions and true-target MD.
    std::array<int,8> residuals_fast(const Board& pos,const std::array<int,N>& true_md)const{
        std::array<int,8> out{};
        for(int s=0;s<2;++s)for(size_t g=0;g<4;++g){
            U64 id=0;int d=0,m=0;
            for(int tile:real_tiles[4*s+g]){int i=pos[tile];id=(id<<5)|mapped[s][i];d+=mapped_md[s][tile][i];m+=true_md[tile];}
            out[4*s+g]=std::max(0,std::abs(pdb.lookup(g,id,d,mapped[s][pos[BLANK]])-target_value[s][g])-m);
        }
        return out;
    }
    // Target-specific Manhattan + LIS line conflict (not the landmark goal).
    int lc(const Board& b)const{
        int h=0;for(int i=0;i<N;++i)if(b[i]!=BLANK)h+=md(i,target_pos[b[i]]);
        for(int axis=0;axis<2;++axis)for(int line=0;line<5;++line){
            int lis[5],len=0,n=0;
            for(int j=0;j<5;++j){
                int tile=b[axis?5*j+line:5*line+j];if(tile==BLANK)continue;
                int t=target_pos[tile];if((axis?t%5:t/5)!=line)continue;
                int v=axis?t/5:t%5;auto it=std::lower_bound(lis,lis+len,v);
                if(it==lis+len)++len;
                *it=v;++n;
            }
            h+=2*(n-len);
        }
        return h;
    }
    int operator()(const Board& b)const{
        int h=lc(b);Board current{};
        for(int i=0;i<N;++i)current[b[i]]=i;
        for(int s=0;s<2;++s){
            auto ps=positions(b,s);int sum=0;
            for(size_t g=0;g<4;++g){
                int m=0;
                for(int x:pdb.groups[g]){
                    int tile=tile_for_label[s?transpose(x):x];
                    m+=md(current[tile],target_pos[tile]);
                }
                int v=std::abs(value(ps,g)-target_value[s][g]);
                sum+=std::max(m,v);
            }
            h=std::max(h,sum);
        }
        return h;
    }
};
}
