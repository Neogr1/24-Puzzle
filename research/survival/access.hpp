#pragma once
#include "puzzle.hpp"

namespace access_rank {
using namespace p24;
// Cost of first entering a cell with the blank. Before that visit its
// original tile is still there. Charge one if that tile moves away from
// its destination, zero otherwise. Revisits within the reached set are free.
struct Terrain {
    uint32_t left, right, up, down;
    static constexpr uint32_t col = 0x108421u, board = (1u << N) - 1;
    static constexpr auto table() {
        std::array<std::array<Terrain,N>,N> rows{};
        for(int p=0;p<N;++p) for(int t=0;t<N;++t){
            uint32_t bit=1u<<p;
            rows[p][t]={p%5>t%5?bit:0, p%5<t%5?bit:0,
                        p/5>t/5?bit:0, p/5<t/5?bit:0};
        }
        return rows;
    }
    uint32_t downhill(uint32_t x) const {
        return ((x<<1)&left)|((x>>1)&right)|((x<<5)&up)|((x>>5)&down);
    }
    static uint32_t neighbors(uint32_t x) {
        return board & (((x<<1)&~col)|((x>>1)&~(col<<4))|(x<<5)|(x>>5));
    }
};
struct Access {
    int blocked=0, sum=0, peak=0;
    bool operator==(const Access&) const = default;
};
inline Access measure(const Board& b,int z){
    static constexpr auto lookup=Terrain::table();
    Terrain t{};
    #pragma GCC unroll 25
    for(int p=0;p<N;++p){
        auto v=lookup[p][b[p]];
        t.left|=v.left; t.right|=v.right; t.up|=v.up; t.down|=v.down;
    }
    // At any price k, saturate all free edges, then pay for one edge.
    // The blank is reached at price zero, even if b[z] differs from z.
    uint32_t reached=1u<<z, required=t.left|t.right|t.up|t.down;
    Access a;
    for(;;){
        uint32_t last;
        do { last=reached; reached|=t.downhill(last); } while(last!=reached);
        int pending=std::popcount(required & ~reached);
        if(!pending)return a;
        if(!a.peak)a.blocked=pending;
        a.sum+=pending;
        ++a.peak;
        reached|=Terrain::neighbors(reached);
    }
}
}
