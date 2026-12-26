#define main solve_main
#include "v12.cpp"
#undef main
int main(){
    Puzzle p(7);p.pdb.load(40);
    auto pick=[&](const Board& pos,int hole){
        uint64_t masks[4][92];int count[4]={};
        for(auto& a:p.pdb.groups)if(!(a.mask>>hole&1)){
            int k=a.value(a.index(pos))/2;
            if(k)masks[k][count[k]++]=a.mask;
        }
        uint64_t seen=0;int gap=0;
        for(int k=3;k;k--)for(int j=0;j<count[k];j++){
            auto m=masks[k][j];if(seen&m)continue;
            seen|=m;gap+=2*k;
        }
        return gap;
    };
    int id,t; Board b{};
    while(cin>>id){
        for(int i=0;i<49;i++){cin>>t;b[i]=t;}
        int z=p.blank(b);
        auto pos=p.inv(b);
        auto e=p.eval(b,z);
        cout<<id<<" "<<e.m<<" "<<e.h<<" "<<pick(pos,48)<<" "<<pick(b,z)<<" "<<p.eval(pos,48).h<<"\n";
    }
}
