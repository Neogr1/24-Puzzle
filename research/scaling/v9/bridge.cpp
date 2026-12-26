// Join a prefix from one independent run and a suffix from another.
#define main hidden_v9
#include "v9.cpp"
#undef main
struct Bridge: Puzzle {
    Bridge():Puzzle(7){
        ensemble.resize(7);
        for(int i:{3,4,5,6})load(i,6);
    }
    struct Cut{double merit;int side,left,right;};
    string join(const Board& b,string a,string c,double secs,int& calls){
        auto end=Clock::now()+chrono::duration_cast<Clock::duration>(chrono::duration<double>(secs));
        if(!replay(b,a)||!replay(b,c))throw logic_error("source");
        string best=a.size()<=c.size()?a:c;
        calls=0;
        if(a==c)return best;
        string paths[]={a,c};
        vector<Board> boards[2],inverse[2];
        for(int t:{0,1}){
            Board r=b;
            boards[t].push_back(r);
            inverse[t].push_back(inv(r));
            for(char ch:paths[t]){
                r=advance(r,string(1,ch),false);
                boards[t].push_back(r);inverse[t].push_back(inv(r));
            }
        }
        active=&ensemble[5];early=4;
        Node home{goal(),48};int zero=initScore(home,0);
        vector<Cut> cuts;
        int cap=best.size();
        for(int t:{0,1}){
            int L=paths[t].size(),R=paths[1-t].size();
            for(int i=1;i<L&&i<cap;i++){
                if(Clock::now()>=end)return best;
                Board x=boards[t][i];
                if(i<=R&&x==boards[1-t][i])continue;
                int z=blank(x);
                for(int j=1;j<R&&j<cap-i;j++){
                    if(j<=L&&boards[1-t][R-j]==boards[t][L-j])continue;
                    int bound=cap-i-j,md=0;Board rel{};
                    auto& p=inverse[1-t][R-j];
                    for(int h=0;h<n;h++){rel[h]=p[x[h]];if(h!=z)md+=dist[h][rel[h]];}
                    if(md>=bound)continue;
                    if(!md){
                        best=paths[t].substr(0,i)+paths[1-t].substr(R-j);cap=i+j;break;
                    }
                    Node node{rel,uint8_t(z)};
                    double pred=(initScore(node,0)-zero)/7850.;
                    double merit=bound-pred-0.052*bound;
                    if(merit>-5)cuts.push_back({merit,t,i,j});
                }
            }
        }
        sort(cuts.begin(),cuts.end(),[](const Cut&a,const Cut&b){return a.merit>b.merit;});
        vector<Cut> used;
        for(auto q:cuts){
            if(Clock::now()>=end)break;
            bool repeat=false;
            for(auto u:used)if(q.side==u.side&&abs(q.left-u.left)+abs(q.right-u.right)<9){repeat=true;break;}
            if(repeat)continue;
            int s=q.side,R=paths[1-s].size(),upper=int(best.size())-q.left-q.right;
            if(upper<1)continue;
            used.push_back(q);
            auto& x=boards[s][q.left];auto& p=inverse[1-s][R-q.right];
            Board rel{};for(int h=0;h<n;h++)rel[h]=p[x[h]];
            for(int k:{0,1}){
                if(Clock::now()>=end)break;
                active=&ensemble[k?6:5];calls++;
                auto got=beam(rel,240,k?0:1000,0,upper,0,end,true,blank(x));
                if(!got.path.empty()){
                    best=paths[s].substr(0,q.left)+got.path+paths[1-s].substr(R-q.right);
                    if(!replay(b,best))throw logic_error("bridge");
                    return best;
                }
            }
        }
        return best;
    }
};
int main(){
    int i,x;Board b{};string a,c;Bridge solver;
    while(cin>>i){
        for(int j=0;j<49;j++){if(!(cin>>x)||x<0||x>=49)return 2;b[j]=x;}
        if(!solver.valid(b)||!(cin>>a>>c))return 2;
        int calls;
        auto start=Clock::now();
        auto path=solver.join(b,a,c,.42,calls);
        if(!solver.replay(b,path))throw logic_error("answer");
        cout<<i<<" "<<calls<<" "<<chrono::duration<double>(Clock::now()-start).count()<<" "<<path<<"\n";
    }
}
