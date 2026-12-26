#define main solve_main
#include "compact.cpp"
#undef main
int main(){
    Puzzle p(7);p.setup(2);
    Board pos{};
    for(int i=0;i<3;i++){
        auto a=p.extra[i*8];
        ifstream raw("pdb/"+to_string(i)+".bin",ios::binary);
        for(int k=0;k<282475249;k++){
            int n=k;
            for(int j=0;j<5;j++){pos[a.t[j]]=n%49;n/=49;}
            if(a.gap(pos)!=raw.get())throw logic_error("mismatch");
        }
        cout<<i<<" verified"<<endl;
    }
}
