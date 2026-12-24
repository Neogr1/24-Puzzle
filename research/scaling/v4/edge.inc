    int16_t local[MAX][4][MAX][MAX]{};
    int residual[MAX][MAX]{};
    void tables(){
        static const int c6[]={
#include "weights6.inc"
        };
        static const int c7[]={
#include "weights7.inc"
        };
        const int* c=w==6?c6:c7;
        auto key=[](int a,int u,int b,int v){return ((a+2)*5+u+2)*25+(b+2)*5+v+2;};
        auto cap=[](int a){return clamp(a,-2,2);};
        for(int i=0;i<n;i++)for(int t=0;t<n;t++){
            int x=abs(i%w-t%w),y=abs(i/w-t/w);
            residual[i][t]=c[max(x,y)*7+min(x,y)];
            for(int m=0;m<4;m++){
                int j=adj[i][m];if(j<0)continue;
                for(int r=0;r<n;r++){
                    if(i==t&&j==r)continue;
                    int d=m%2?1:-1;
                    int a=cap(d*(m<2?t/w-i/w:t%w-i%w)),b=cap(-d*(m<2?r/w-j/w:r%w-j%w));
                    int u=cap(m<2?t%w-i%w:t/w-i/w),v=cap(m<2?r%w-j%w:r/w-j/w);
                    local[i][m][t][r]=c[49+min({key(a,u,b,v),key(a,-u,b,-v),key(b,v,a,u),key(b,-v,a,-u)})];
                }
            }
        }
    }
    int extra(int i,int t,int z,const Board& b)const{
        int h=0;
        for(int m=0;m<4;m++){
            int j=adj[i][m];if(j>=0&&j!=z)h+=local[i][m][t][b[j]];
        }
        return h;
    }
    int coef=0,tile=0;
