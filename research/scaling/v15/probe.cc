#define main solver_main
#include "../v11/v11.cpp"
#undef main
int main(){
 Puzzle p(7);p.ensemble.resize(7);
 for(int i=3;i<7;i++)p.load(i,6);
 string path;Board b{};int t;
 while(cin>>t){
    b[0]=t;for(int i=1;i<49;i++){cin>>t;b[i]=t;}cin>>path;
    vector<Board> c{b};vector<int> z{p.blank(b)};
    for(char m:path){
        int q=p.adj[z.back()][find(MOVE,MOVE+4,m)-MOVE];swap(b[q],b[z.back()]);z.push_back(q);c.push_back(b);
    }
    for(int d=5;d<=int(path.size());d+=5)for(int l=0;l+d<=int(path.size());l+=13){
        Board dest=p.inv(c[l+d]),r{};
        for(int j=0;j<49;j++)r[j]=dest[c[l][j]];
        Node a{r,uint8_t(z[l])},home{p.goal(),48};
        cout<<d;
        for(int model:{5,6}){
            p.active=&p.ensemble[model];
            cout<<" "<<p.initScore(a,0)-p.initScore(home,0)-7850*d;
        }
        cout<<"\n";
    }
 }
}
