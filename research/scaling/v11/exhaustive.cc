#define main solver_main
#include "v11.cpp"
#undef main
#include <cassert>
int main(){
    Puzzle p(7);
    p.ensemble.resize(7);
    int trials=0;
    for(int idx:{3,4,5,6}){
        p.load(idx,6);
        const auto& weights=p.ensemble[idx];
        ifstream raw(idx==6?"../v9/dist7.txt":idx==5?"../v8/mix11_7.txt":idx==4?"../v6/a6_7.txt":"../v5/refined/phase1_7.txt");
        int pair[625],k;
        for(int i=0;i<49;i++)for(int t=0;t<49;t++){
            raw>>k;
            assert(k==weights.single[i][t]);
        }
        for(auto& x:pair)raw>>x;
        for(int x:weights.square){raw>>k;assert(k==x);}
        assert(raw);
        auto key=[](int a,int b,int c,int e){
            auto C=[](int x){return clamp(x,-2,2)+2;};
            return ((C(a)*5+C(b))*5+C(c))*5+C(e);
        };
        for(int i=0;i<49;i++)for(int m=0;m<4;m++){
            int j=p.adj[i][m];if(j<0)continue;
            for(int t=0;t<49;t++)for(int u=0;u<49;u++){
                int x=t%7-i%7,y=t/7-i/7,dx=u%7-j%7,dy=u/7-j/7,d=m%2?1:-1;
                int a=d*(m<2?y:x),b=-d*(m<2?dy:dx),l=m<2?x:y,q=m<2?dx:dy;
                int full=pair[min({key(a,l,b,q),key(a,-l,b,-q),key(b,q,a,l),key(b,-q,a,-l)})];
                assert(full==weights.pairCost[m][p.unit[i][t]][p.unit[j][u]]);
                trials++;
            }
            for(int x=0;x<=25;x++)assert(!weights.pairCost[m][x][25]);
        }
    }
    cout<<trials<<" adjacent pair entries checked, including impossible equal tile labels\n";
    static_assert(sizeof(int16_t)==2);
    cout<<"pair bytes "<<49*4*49*49*2<<" -> "<<sizeof(p.ensemble[3].pairCost)<<"\n";
    cout<<"bytes per evaluator "<<(10000+49*49)*4+49*4*49*49*2<<" -> "<<sizeof(Puzzle::Weights)<<"\n";
    Puzzle::Trail trail;
    for(int repeat=0;repeat<2;repeat++){
        trail.clear();
        for(unsigned i=0;i<30000;i++){
            uint32_t parent=i==0?UINT32_MAX:(i%2==0?i-1:0);
            trail.push_back({parent,uint8_t(i%4),uint8_t((i/4)%2)});
            auto e=trail[i];
            assert(e.parent==parent&&e.move==i%4&&e.side==(i/4)%2);
        }
    }
    cout<<"60000 packed records checked including long links and reset\n";
}
