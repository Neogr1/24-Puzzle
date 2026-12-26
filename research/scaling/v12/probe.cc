#define main solve_main
#include "v12.cpp"
#undef main
int main(int argc,char**argv){
    Puzzle p(7);p.pdb.load(atoi(argv[1]));
    int id,t;Board b{};
    while(cin>>id){
        for(int i=0;i<49;i++){cin>>t;b[i]=t;}
        int z=p.blank(b);Node a{b,uint8_t(z)};
        auto pos=p.inv(b);
        int md=p.eval(b,z).m,lc=p.eval(b,z).h;
        cout<<id<<","<<md<<","<<lc<<","<<p.pdb.sum(pos,48)<<","<<p.pdb.sum(b,z)<<"\n";
    }
}
