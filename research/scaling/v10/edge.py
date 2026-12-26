from common import *
s=Path('../v8/teacher.cpp').read_text()
s=s.replace('constexpr int M=14000;', '''constexpr int M=17500;
int wall[49][4][49][49];
inline int extra(int i,int j,int t,int u){
    int ax=i/7,ay=i%7,bx=j/7,by=j%7,tx=t/7,ty=t%7,ux=u/7,uy=u%7;
    if(ax==bx)swap(ax,ay),swap(bx,by),swap(tx,ty),swap(ux,uy);
    if(ax>bx)swap(ax,bx),swap(tx,ux),swap(ty,uy);
    auto K=[](int a,int b,int c,int d){auto C=[](int x){return clamp(x,-2,2)+2;};return ((C(a)*5+C(b))*5+C(c))*5+C(d);};
    int a=tx-ax,b=bx-ux,c=ty-ay,d=uy-ay;
    if(ax==0||bx==6){
        if(bx==6)swap(a,b),swap(c,d);
        return min(K(a,c,b,d),K(a,-c,b,-d))+(ay==0||ay==6?625:0);
    }
    if(ay==0||ay==6){
        if(ay==6)c=-c,d=-d;
        return 1250+min(K(a,c,b,d),K(b,d,a,c));
    }
    if(ay==1||ay==5){
        if(ay==5)c=-c,d=-d;
        return 1875+min(K(a,c,b,d),K(b,d,a,c));
    }
    return 2500+min({K(a,c,b,d),K(a,-c,b,-d),K(b,d,a,c),K(b,-d,a,-c)});
}
''')
s=s.replace('pairid[i][m][t][u]=min','wall[i][m][t][u]=extra(i,j,t,u);pairid[i][m][t][u]=min')
s=s.replace('if(q>=0&&q!=z)add(2500+pairid[i][m][b[i]][b[q]],sign);','if(q>=0&&q!=z){add(2500+pairid[i][m][b[i]][b[q]],sign);add(14000+wall[i][m][b[i]][b[q]],.6*sign);}')
s=s.replace('out<<"\\n";\n }\n};','out<<"\\n";for(int i=0;i<3125;i++)out<<lround(600*vals[14000+i])<<" ";out<<"\\n";\n }\n};')
s=s.replace('440000','640000').replace('180000','280000').replace('teacher"+','edge"+')
assert '600*vals' in s
Path('train.cpp').write_text(s)
Path('edge.h').write_text(s[s.index('inline int extra'):s.index('void tables()')].rstrip()+"\n")
