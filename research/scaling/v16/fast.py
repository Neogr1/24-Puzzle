from gen import *
s=base.replace('    int adj[MAX]', '''    struct Legal{uint8_t n=0,m[4],q[4];};
    Legal legal[49][5]{};
    int adj[MAX]''')
s=s.replace('            trans[p]=','''            for(int prev=0;prev<5;prev++)for(int m=0;m<4;m++)if(adj[p][m]>=0&&m!=(prev^1)){
                auto& u=legal[p][prev];
                u.m[u.n]=m;u.q[u.n++]=adj[p][m];
            }
            trans[p]=''')
s=s.replace('''                for(int m=0;m<4;m++){
                    int q=adj[a.z][m];if(q<0||m==(a.prev[side]^1))continue;''','''                const auto& list=legal[a.z][min(4,int(a.prev[side]))];
                for(int branch=0;branch<list.n;branch++){
                    int m=list.m[branch],q=list.q[branch];''')
save(s,'moves')
s=s.replace('int16_t square[10000]', '''int16_t ds[49][4][49];
        int16_t square[10000]''')
s=s.replace('auto& [square,single,pairCost]', 'auto& [ds,square,single,pairCost]')
s=s.replace('        if(idx==3)for(int z=', '''        for(int z=0;z<n;z++)for(int m=0;m<4;m++){
            int q=adj[z][m];if(q<0)continue;
            for(int t=0;t<n;t++){
                int v=single[z][t]-single[q][t]+single[t][z]-single[t][q];
                if(v < -32768||v>32767)throw logic_error("overflow");
                ds[z][m][t]=v;
            }
        }
        if(idx==3)for(int z=''')
s=s.replace('int v=active->single[z][t]-active->single[q][t];','int v=active->ds[z][m][t];').replace('        v+=active->single[t][z]-active->single[t][q];','')
s=s.replace('    int around(','''    int armCost(const array<uint8_t,50>& b,int i,int t,int skip)const{
        int val=0,row=unit[i][t];
        #pragma GCC unroll 3
        for(int k=1;k<=3;k++){
            int m=skip^k;
            val+=active->pairCost[m][row][b[safe[i][m]]];
        }
        return val;
    }
    int around(''').replace('around(a.fwd,z,t,q)-around(a.fwd,q,t,z)','armCost(a.fwd,z,t,m)-armCost(a.fwd,q,t,m^1)')
s=s.replace('    struct Offset{','    struct alignas(64) Offset{')
save(s,'fast')
save(base,'base')
