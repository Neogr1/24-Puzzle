from pathlib import Path
s=Path('search.cpp').read_text()
s=s.replace('int square[10000]', 'int square[30000],trip[1000]{}')
s=s.replace('int experiment=0,noise=0;', '''int experiment=0,noise=0,shape=0;
    int edge[MAX]{},tr[10]{},beg[MAX][5][10],cnt[MAX][5]{};''')
s=s.replace('idx==4?"a"+to_string(experiment%10)', 'idx==4?(shape?"b"+to_string(shape):"a")+to_string(experiment%10)')
s=s.replace('for(auto& x:square)f>>x;','''for(int i=0;i<(idx==4&&shape?30000:10000);i++)f>>square[i];
        if(idx==4&&shape)for(int i=0;i<1000;i++)f>>trip[i];
        else for(int i=10000;i<30000;i++)square[i]=square[i%10000];
        for(int i=0;i<10;i++)tr[i]=i==9?9:i%3*3+i/3;
        for(int i=0;i<n;i++)edge[i]=10000*((i%w==0||i%w==w-2)+(i/w==0||i/w==w-2));''')
s=s.replace('if(m==4)continue;', '''if(!idx)for(int k=0;k<n;k++)for(int d:{1,w}){
                if(d==1?k%w>=w-2:k>=n-2*w)continue;
                auto hit=[&](int x){return k==x||k+d==x||k+2*d==x;};
                if(hit(i)||hit(j)){int& r=cnt[i][m];if(r>=10)throw logic_error("tri");beg[i][m][r++]=k+(d==1?0:MAX);}
            }
            if(m==4)continue;''')
s=s.replace('int sq(const Board& c,int i)const{return active->square[c[i]', '''int triple(const Board& c,int i)const{
        if(i<MAX)return active->trip[c[i]+10*c[i+1]+100*c[i+2]];
        i-=MAX;
        return active->trip[tr[c[i]]+10*tr[c[i+w]]+100*tr[c[i+2*w]]];
    }
    int sq(const Board& c,int i)const{return active->square[edge[i]+c[i]''')
s=s.replace('if(quad)for(int i=0;', '''if(shape&1)for(int i=0;i<n;i++){
            if(i%w<w-2)val+=triple(c,i);
            if(i<n-2*w)val+=triple(c,i+MAX);
        }
        if(quad)for(int i=0;''')
s=s.replace('if(useReverse){','''if(shape&1)for(int k=0;k<cnt[z][m];k++){
            int i=beg[z][m][k];v+=triple(c.c,i)-triple(a.c,i);
        }
        if(useReverse){
            if(shape&1){
                c.d[t]=code[t][z];
                for(int k=0;k<cnt[t][4];k++){
                    int i=beg[t][4][k];v+=triple(c.d,i)-triple(a.d,i);
                }
            }''')
s=s.replace('p.experiment=stoi(argv[3]);','p.experiment=stoi(argv[3])%100;p.shape=stoi(argv[3])/100;').replace('4+(p.experiment%10!=0)','4+(p.experiment%10!=0||p.shape)').replace('if(experiment%10)model','if(experiment%10||shape)model')
s=s.replace('auto& [square,single,pairCost]','auto& [square,trip,single,pairCost]')
Path('extended.cpp').write_text(s)
