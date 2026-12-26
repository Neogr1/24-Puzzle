from pathlib import Path
base=Path('../v10/v10.cpp').read_text()
def compact(s):
    s=s.replace('int16_t pairCost[MAX][4][MAX][MAX]{};', 'int16_t pairCost[4][26][26]{};')
    s=s.replace('int code[MAX][MAX];', 'int code[MAX][MAX]; uint8_t unit[MAX][MAX]; int safe[MAX][4];')
    s=s.replace('            code[i][t]=','''            unit[i][t]=12+clamp(t%w-i%w,-2,2)+5*clamp(t/w-i/w,-2,2);
            code[i][t]=''')
    s=s.replace('int j=m==4?i:adj[i][m];if(j<0)continue;', 'int j=m==4?i:adj[i][m];if(m!=4)safe[i][m]=max(0,j);if(j<0)continue;')
    s=s.replace('pairCost[i][m][t][u]=','pairCost[m][unit[i][t]][unit[j][u]]=')
    s=s.replace('active->pairCost[i][m][b[i]][b[j]]','active->pairCost[m][unit[i][b[i]]][unit[j][b[j]]]')
    i=s.index('    int around(')
    s=s[:i]+'''    int around(const Board& b,int i,int t,int z)const{
        int val=0;
        const int row=unit[i][t];
        #pragma GCC unroll 4
        for(int m=0;m<4;m++){
            int j=safe[i][m];
            int col=unit[j][b[j]];
            val+=active->pairCost[m][row][(adj[i][m]<0||j==z)?25:col];
        }
        return val;
    }
    int inversePairs(const Board& b,int i,int t,int old,int z)const{
        int val=0;
        int x=unit[i][t],y=unit[i][old];
        #pragma GCC unroll 4
        for(int m=0;m<4;m++){
            int j=safe[i][m],col=unit[j][b[j]];
            col=(adj[i][m]<0||j==z)?25:col;
            val+=active->pairCost[m][x][col]-active->pairCost[m][y][col];
        }
        return val;
    }
''' +s[s.index('    int full(',i):]
    s=s.replace('around(c.b,z,q)-around(a.b,q,z)','around(a.b,z,t,q)-around(a.b,q,t,z)')
    s=s.replace('around(c.pos,t,h)-around(a.pos,t,h)','inversePairs(a.pos,t,z,q,h)')
    return s
def limit(s,N=36):
    return s.replace('j<1200',f'j<{N}').replace('if(!ans.path.empty()&&int(ans.path.size())>lb)polish(b,ans,end,passes);','')
if __name__=='__main__':
    Path('old.cpp').write_text(limit(base))
    Path('tiny.cpp').write_text(limit(compact(base)))
