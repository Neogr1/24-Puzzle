#include "search.hpp"
#include "join_layer.hpp"
#include <iostream>
#include <random>
#include <set>
using namespace p24;
int main(){
    Heuristic h;h.fast_lines=true;h.lazy_partitions=true;std::mt19937 rd(42);int hits=0;
    std::set<int> seen;
    for(int i=0;i<256;i++){
        struct {Board b=goal();} c;
        int last=-1;std::string seed;
        for(int d=0;d<18+i%2;d++){
            int m;
            do {m=rd()%4;} while(m==(last^1)||neighbor(blank(c.b),m)<0);
            reverse_corner::step(c.b,m);seed=LABEL[m^1]+seed;last=m;
        }
        // Padding creates an intentionally loose legal incumbent for this smoke test.
        seed+="LRLR";
        seen.insert(blank(c.b));
        auto end=Clock::now()+std::chrono::seconds(1);
        Board anchor=c.b;std::string shift;
        auto dist=[](int p){return std::min(p/5,4-p/5)+std::min(p%5,4-p%5);};
        while(!reverse_corner::corner(blank(anchor))){
            int z=blank(anchor),pick=-1;
            for(int m=0;m<4;m++){
                int q=neighbor(z,m);
                if(q<0||int(shift.size())+1+dist(q)>4)continue;
                if(pick<0||dist(q)<dist(neighbor(z,pick)))pick=m;
                if(LABEL[m]==seed.at(shift.size())){pick=m;break;}
            }
            if(pick<0)throw std::logic_error("anchor");
            reverse_corner::step(anchor,pick);shift+=LABEL[pick];
        }
        auto rp=reverse_corner::normalize(anchor);
        // Transform the original start into the anchor's coordinates.
        Board destination=goal();
        for(auto it=shift.rbegin();it!=shift.rend();it++)
            reverse_corner::step(destination,reverse_corner::move_rotate(reverse_corner::move_id(*it)^1,rp.rotation));
        Rim rim(destination,end);

        for(auto& [key,tail]:rim.ends){
            if((Hash{}(key)&127)!=0)continue;
            auto check=unpack(key);
            for(char x:tail) reverse_corner::step(check,reverse_corner::move_id(x));
            if(check!=destination||tail.size()>Rim::radius)return 3;
        }
        auto back=reverse_corner::to_reverse(seed,rp.rotation);
        auto b=rp.board;
        for(char x:back) reverse_corner::step(b,reverse_corner::move_id(x));
        if(b!=destination)return 1;
        BeamStats stats;JoinBeam beam(rp.board,h,stats,6);
        beam.rim=&rim;beam.offset=shift.size();bool ok=true;
        if(beam.pass(512,i,end,back,ok,h(rp.board))){
            auto p=reverse_corner::from_reverse(back,rp.rotation);
            if(!replay(c.b,p)||p.size()>=seed.size())return 2;
            hits++;
        }
    }
    std::cout<<seen.size()<<" blank positions and "<<hits<<" shortened witnesses out of 256\n";
    return seen.size()==25&&hits>0?0:4;
}
