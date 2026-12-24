    int square[10000],single[MAX][MAX],code[MAX][MAX];
    int16_t pairCost[MAX][4][MAX][MAX]{};
    int squares[MAX][5][6]{},num[MAX][5]{};
    int blend=0,useReverse=1,quad=1,pairOn=1;
    void load(){
        ifstream f("lut"+to_string(w)+".txt");
        for(int i=0;i<n;i++)for(int t=0;t<n;t++){
            f>>single[i][t];
            code[i][t]=4+clamp(t%w-i%w,-1,1)+3*clamp(t/w-i/w,-1,1);
        }
        int pair[625];for(auto& x:pair)f>>x;
        for(auto& x:square)f>>x;
        if(!f)throw runtime_error("missing rank data");
        for(int i=0;i<n;i++)for(int m=0;m<5;m++){
            int j=m==4?i:adj[i][m];if(j<0)continue;
            for(int k=0;k<n-w;k++)if(k%w!=w-1){
                auto hit=[&](int x){return k==x||k+1==x||k+w==x||k+w+1==x;};
                if(hit(i)||hit(j))squares[i][m][num[i][m]++]=k;
            }
            if(m==4)continue;
            auto key=[](int a,int b,int c,int e){auto C=[](int x){return clamp(x,-2,2)+2;};return ((C(a)*5+C(b))*5+C(c))*5+C(e);};
            for(int t=0;t<n;t++)for(int u=0;u<n;u++){
                int x=t%w-i%w,y=t/w-i/w,dx=u%w-j%w,dy=u/w-j/w,d=m%2?1:-1;
                int a=d*(m<2?y:x),b=-d*(m<2?dy:dx),p=m<2?x:y,q=m<2?dx:dy;
                pairCost[i][m][t][u]=pair[min({key(a,p,b,q),key(a,-p,b,-q),key(b,q,a,p),key(b,-q,a,-p)})];
            }
        }
    }
    int sq(const Board& c,int i)const{return square[c[i]+10*c[i+1]+100*c[i+w]+1000*c[i+w+1]];}
    int around(const Board& b,int i,int z)const{
        int val=0;
        for(int m=0;m<4;m++){int j=adj[i][m];if(j>=0&&j!=z)val+=pairCost[i][m][b[i]][b[j]];}
        return val;
    }
    int full(const Board& b,int z,Board& c)const{
        int val=0;
        for(int i=0;i<n;i++){
            c[i]=i==z?9:code[i][b[i]];
            if(i==z)continue;
            val+=single[i][b[i]];
            if(pairOn)for(int m:{1,3}){int j=adj[i][m];if(j>=0&&j!=z)val+=pairCost[i][m][b[i]][b[j]];}
        }
        if(quad)for(int i=0;i<n-w;i++)if(i%w!=w-1)val+=sq(c,i);
        return val;
    }
    int initScore(Node& a,int rank)const{
        a.pos=inv(a.b);
        int v=full(a.b,a.z,a.c);
        if(useReverse)v+=full(a.pos,a.b[a.z],a.d);
        else v*=2;
        return (10-blend)*priority(a.b,a.z,rank)+blend*v;
    }
    int delta(const Node& a,Node& c,int rank,int m)const{
        int z=a.z,q=c.z,t=a.b[q],h=a.b[z];
        c.pos[t]=z;c.pos[h]=q;
        int v=single[z][t]-single[q][t];
        if(pairOn)v+=around(c.b,z,q)-around(a.b,q,z);
        c.c[z]=code[z][t];c.c[q]=9;
        if(quad)for(int k=0;k<num[z][m];k++){
            int i=squares[z][m][k];v+=sq(c.c,i)-sq(a.c,i);
        }
        if(useReverse){
            v+=single[t][z]-single[t][q];
            if(pairOn)v+=around(c.pos,t,h)-around(a.pos,t,h);
            c.d[t]=code[t][z];
            if(quad)for(int k=0;k<num[t][4];k++){
                int i=squares[t][4][k];v+=sq(c.d,i)-sq(a.d,i);
            }
        }else v*=2;
        return a.score+blend*v+(10-blend)*(update(a,c,rank)-a.score);
    }
