from pathlib import Path
s=Path('engine.cpp').read_text()
a=s.index('    int priority(')
s=s[:a]+'''    int mode=0;
    int arrow[MAX][MAX]{};
    int incoming(const Board& b,int z,int i)const{
        if(i==z||b[i]==i)return 0;
        int count=0;
        for(int u:adj[i])if(u>=0&&u!=z&&dist[i][b[u]]<dist[u][b[u]])
            count+=dist[u][b[i]]>=dist[i][b[i]]?2:1;
        return count==0?3:count==1?2:count==2?1:0;
    }
    int outgoing(const Board& b,int z,int i)const{
        if(i==z||b[i]==i)return 0;
        for(int u:adj[i])if(u>=0&&dist[u][b[i]]<dist[i][b[i]]&&(u==z||b[u]!=u))return 0;
        return 2;
    }
    int extra(const Board& b,int z,int i)const{
        int v=mode%8;
        if(!v)return 0;
        if(v==1)return 7*incoming(b,z,i);
        if(v==2)return 15*incoming(b,z,i);
        if(v==3)return 10*incoming(b,z,i)+13*outgoing(b,z,i);
        if(v==4)return 22*outgoing(b,z,i);
        if(v==5)return 23*incoming(b,z,i)+25*outgoing(b,z,i);
        if(v==6)return 32*incoming(b,z,i);
        return 7*incoming(b,z,i)+6*outgoing(b,z,i);
    }
'''+s[a:]
s=s.replace('score+=cost[rank][i][b[i]];', 'score+=cost[rank][i][b[i]]+extra(b,z,i);')
s=s.replace('        return score;\n    }\n    struct Answer','''        if(mode%8){
            score+=extra(c.b,q,z)-extra(a.b,z,q);
            for(int i:adj[z])if(i>=0&&i!=q)score+=extra(c.b,q,i)-extra(a.b,z,i);
            for(int i:adj[q])if(i>=0&&i!=z)score+=extra(c.b,q,i)-extra(a.b,z,i);
        }
        return score;
    }
    struct Answer''')
s=s.replace('int variant=arm==0?mix[j%12]:arm;', 'int variant=arm<8?4:8;')
s=s.replace('int passes;auto ans','p.mode=arm;int passes;auto ans')
Path('flow.cpp').write_text(s)
