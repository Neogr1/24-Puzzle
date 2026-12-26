#define main solve_main
#include "solver.cpp"
#undef main
int main(){
    Puzzle p(7);p.setup(2);
    Board b{};int id,t;
    while(cin>>id){
        for(int i=0;i<49;i++){cin>>t;b[i]=t;}
        int z=p.blank(b),f,g,x,y;
        auto pos=p.inv(b);
        int a=p.combined(pos,48,f,g),c=p.combined(b,z,x,y);
        auto e=p.eval(b,z);
        cout<<id<<" "<<e.m<<" "<<e.h<<" "<<max(f,x)<<" "<<max(g,y)<<" "<<max(a,c)<<"\n";
    }
}
