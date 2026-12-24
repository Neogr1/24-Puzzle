    // Only the line entered or left by the moved tile can change its LIS penalty.
    int line(const Board& b,int blank,int t,bool vertical)const{
        int x[7],k=0;
        for(int j=0;j<w;j++){
            int p=vertical?t/w*w+j:j*w+t%w;
            if(p==blank)continue;
            if(vertical && b[p]/w==t/w)x[k++]=b[p]%w;
            if(!vertical && b[p]%w==t%w)x[k++]=b[p]/w;
        }
        return lis(x,k);
    }
    int update(const Node& a,const Node& c,int rank)const{
        int z=a.z,q=c.z,t=a.b[q];
        bool v=z/w!=q/w;
        int change=0;
        if(v?(t/w==z/w||t/w==q/w):(t%w==z%w||t%w==q%w))
            change=line(c.b,q,t,v)-line(a.b,z,t,v);
        int co=0;
        for(int p:adj[q])if(p>=0&&p!=z)co-=dist[t][a.b[p]]-1;
        for(int p:adj[z])if(p>=0&&p!=q)co+=dist[t][c.b[p]]-1;
        return a.score+180*change+(rank==0?3:4)*co+cost[rank][z][t]-cost[rank][q][t];
    }
