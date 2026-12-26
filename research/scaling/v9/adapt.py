from pathlib import Path
s=Path('../v8/v8.cpp').read_text().replace('"mix11_7.txt"','"../v8/mix11_7.txt"').replace('"weights.inc"','"../v8/weights.inc"')
s=s.replace('int cycle=option;', 'int cycle=11;')
s=s.replace('if(!(p.option>=1&&p.option<=12)&&p.option!=24121&&p.option!=5121&&p.option!=4121&&p.option!=8121)', 'if(p.option<1||p.option>99)')
s=s.replace('            if(int(keys.size())>width){','''            int take=width;
            if(zero&&startZ>=0&&upper>60&&!keys.empty()){
                int left=upper-depth-2;
                int line=left*(active==&ensemble[5]?7850:7900);
                int minval=min_element(keys.begin(),keys.end(),[](const Pick& a,const Pick& b){return a.score<b.score;})->score;
                int space=(line+zero-minval)/1000;
                int rule=option%10;
                if(rule==1)take=clamp(width*(space+12)/55,width/5,width);
                if(rule==2)take=clamp(width*(space+16)/90,width/8,width);
                if(rule==3)take=clamp(width*(90-space)/65,width/5,width);
                if(rule==4)take=left<55?width:width/3;
                if(rule==5)take=left<80?width/3:width;
                if(rule==6)take=clamp(width*(left+12)/170,width/5,width);
                if(rule==7)take=clamp(width*(160-left)/130,width/5,width);
                if(rule==8)take=width/2;
                if(rule==9)take=width/3;
            }
            if(int(keys.size())>take){''')
s=s.replace('keys.begin()+width,keys.end(),cmp);keys.resize(width);','keys.begin()+take,keys.end(),cmp);keys.resize(take);')
s=s.replace('if(cadence==1)width','''if(option>=10)width=width*3/2;
                if(cadence==1)width''')
Path('adapt.cpp').write_text(s)
