from pathlib import Path
s=Path('anneal.cpp').read_text().replace('ifstream f(idx==4?', 'ifstream f(idx==5?"mix11_7.txt":idx==4?').replace('p.ensemble.resize(4+p.chosen);','p.ensemble.resize(6);')
s=s.replace('int walk=option%10;', '''int choice=option%10,walk=(option/10)%10,ranker=option/100;
        mt19937 pick(183023);
        Node identity{goal(),uint8_t(n-1)};
        blend=10;active=&ensemble[4];const int s1=initScore(identity,0);
        active=&ensemble[3];const int s2=initScore(identity,0);''')
s=s.replace('option>=10?100:340','100')
s=s.replace('active=&ensemble[model];','''if(ranker==1||(ranker==2&&j%2)||(ranker==3&&j>=4))model=5;
            active=&ensemble[model];''')
s=s.replace('                // Preserve one end', '''                if(choice){
                    auto saved=active;
                    int trials=choice==1?3:choice==2?8:choice==3?24:6;
                    double best=-1e9;
                    for(int it=0;it<trials;it++){
                        int k=it?8+pick()%max(1,up*60/100):cut;
                        if(choice==9)k=up/4+pick()%max(1,up*55/100);
                        k=min(k,max(0,up-20));
                        string x=j%2?ans.path.substr(0,k):string();
                        string y=j%2?string():ans.path.substr(up-k);
                        Board st=advance(b,x,false),tar=inv(advance(goal(),y,true)),r{};
                        int hole=blank(st),md=0,live=0,diag=0,far=0;
                        int span=up-k;
                        for(int i=0;i<n;i++){
                            r[i]=tar[st[i]];if(i==hole)continue;
                            int d=dist[i][r[i]];md+=d;live+=d>0;diag+=(i/w!=r[i]/w&&i%w!=r[i]%w);far+=d*d;
                        }
                        Node a{r,uint8_t(hole)};
                        active=&ensemble[4];double cost1=(initScore(a,0)-s1)*.0001;
                        active=&ensemble[3];double cost2=(initScore(a,0)-s2)*.0001;
                        static const double c[]={
#include "weights.inc"
                        };
                        double val=c[0]*span+c[1]*md+c[2]*live+c[3]*diag+c[4]*far+c[5]*cost1+c[6]*cost2+
                            (c[7]*span+c[8]*live+c[9]*(span-md))*span/100.;
                        if(choice==4)val=span*.8-cost1;
                        if(choice==5)val=span*.85-cost1;
                        if(choice==6)val=span*.75-cost1;
                        if(choice==7)val-=.007*span;
                        if(choice==8)val+=.007*span;
                        if(val>best){cut=k;best=val;}
                    }
                    active=saved;
                }
                // Preserve one end''')
s=s.replace('p.option>18','p.option>399')
Path('predict.cpp').write_text(s)
