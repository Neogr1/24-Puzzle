from common import *
s=instrument(v9).replace('struct Puzzle{','#include "edge.h"\nstruct Puzzle{')
s=s.replace('ifstream f(idx==6?', 'ifstream f(idx==7?("w"+to_string(option%10)+".txt"):idx==6?')
s=s.replace('        if(!f)throw', '''        int feature[3125]{};
        if(idx==7)for(auto& x:feature)f>>x;
        if(!f)throw''')
s=s.replace('key(b,-q,a,-p)})];','key(b,-q,a,-p)})]+(idx==7?feature[extra(i,j,t,u)]:0);')
s=s.replace('    cerr<<"setup seconds=', '''    p.load(7,6);
    int mix=(p.option/10)%10;
    if(mix){
        auto& a=p.ensemble[7];auto& b=p.ensemble[5];
        auto blend=[&](int x,int y){return (x*(4-mix)+y*mix)/4;};
        for(int i=0;i<10000;i++)a.square[i]=blend(a.square[i],b.square[i]);
        for(int i=0;i<49;i++)for(int t=0;t<49;t++){
            a.single[i][t]=blend(a.single[i][t],b.single[i][t]);
            for(int m=0;m<4;m++)for(int u=0;u<49;u++)a.pairCost[i][m][t][u]=blend(a.pairCost[i][m][t][u],b.pairCost[i][m][t][u]);
        }
    }
    cerr<<"setup seconds=''').replace('p.ensemble.resize(7)','p.ensemble.resize(8)')
s=s.replace('            active=&ensemble[model];','''            if((option/100==0&&model==5)||(option/100==1&&model==6)||
               (option/100==2&&round%3==0)||option/100==3)model=7;
            active=&ensemble[model];''')
Path('wall.cpp').write_text(s)
