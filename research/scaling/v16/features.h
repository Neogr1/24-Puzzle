    using Stats=array<float,32>;
    Stats features(const Board& a,int z,int len,int L,int width,int extra,int rev,int model,int lhs,int rhs,int j,const string& path){
        Stats x{};int md=0,live=0,diag=0,far=0;
        for(int i=0;i<n;i++)if(i!=z){
            int d=dist[i][a[i]];md+=d;live+=d>0;diag+=i/w!=a[i]/w&&i%w!=a[i]%w;far+=d*d;
        }
        x[0]=len;x[1]=L;x[2]=width;x[3]=extra;x[4]=rev;x[5]=model;x[6]=lhs;x[7]=rhs;x[8]=j;
        x[9]=md;x[10]=live;x[11]=diag;x[12]=far;x[13]=len-md;x[14]=eval(a,z).h-md;
        x[15]=early;
        auto old=active;
        Node goalNode{goal(),48},u{a,uint8_t(z)};
        float v[4]{};
        for(int k=3;k<7;k++){
            active=&ensemble[k];
            v[k-3]=(initScore(u,0)-initScore(goalNode,0))/7850.f;
            x[16+k-3]=len-v[k-3];
        }
        x[20]=v[0]-v[2];x[21]=v[1]-v[2];x[22]=v[3]-v[2];
        active=old;
        int zero=initScore(goalNode,0);
        Board b=rev?inv(a):a;
        int q=rev?a[z]:z,at=0;
        float score=v[model-3];
        int cuts[4]={min(8,len/5),min(24,len/3),len/2,3*len/4};
        for(int k=0;k<4;k++){
            while(at<cuts[k]){
                int idx=rev?lhs+len-1-at:lhs+at;
                int m=(find(MOVE,MOVE+4,path[idx])-MOVE)^rev,r=adj[q][m];
                if(r<0)throw logic_error("trace");
                swap(b[q],b[r]);q=r;at++;
            }
            Node node{b,uint8_t(q)};
            float gap=len-at-(initScore(node,0)-zero)/7850.f;
            x[23+k]=gap;x[27+k]=gap-len+score;
        }
        x[31]=float(len)/L;
        return x;
    }
