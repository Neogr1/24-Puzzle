from common import *
s=instrument(v9).replace('int md=0;};','int md=0; int family=0;};')
s=s.replace('for(int at:order){auto& a=cur[at];','''int periodA=option/10==1?4:option/10==2?9:option/10==3?16:option/10==4?25:1;
            for(int at:order){auto& a=cur[at];
                if(depth%periodA==0)a.family=at;''')
s=s.replace('                nth_element(keys.begin()', '''                // Keep each family's strongest proposal at full priority.
                int scale=option%10==1?2500:option%10==2?7000:option%10==3?14000:option%10==4?30000:85000;
                static thread_local vector<int> best;
                best.assign(width*4+50,-1);
                for(int i=0;i<int(keys.size());i++){
                    auto& a=next[keys[i].index];int group=option/10==5?a.z:a.family;
                    int& k=best[group];
                    if(k<0)k=i;
                    else if(cmp(keys[i],keys[k])){keys[k].score+=scale;k=i;}
                    else keys[i].score+=scale;
                }
                nth_element(keys.begin()''')
Path('diverse.cpp').write_text(s)
