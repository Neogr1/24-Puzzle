from pathlib import Path
s=Path('memory.cpp').read_text()
s=s.replace('int method=option/20;', 'int method=0;int tactic=option/10;')
s=s.replace('int rule=option%20;', 'int rule=option%10;')
s=s.replace('if(option%20>=10&&early<6','if(false&&early<6')
s=s.replace('string head,tail;', 'string head,tail;mt19937_64 dice(312+j);')
s=s.replace('                head=ans.path.substr(0,lhs);tail=ans.path.substr(up-rhs);','''                if(tactic>=3&&up>90){
                    // Find bridges between the two ends, leaving a movable seam.
                    int share=tactic==3?12:tactic==4?28:tactic==5?50:80;
                    int extra=min(up-cut-30,int(dice()%share));
                    if(tactic<6||round%3!=0){
                        if(lhs)rhs=extra;else lhs=extra;
                    }
                }
                head=ans.path.substr(0,lhs);tail=ans.path.substr(up-rhs);''')
s=s.replace('first=lhs?0:1000;', '''first=j%2?0:1000;
                if(tactic==1||(tactic==2&&round%3==1))first=1000-first;
                if(tactic>=7){
                    int off=2+dice()%max(1,up/(tactic==7?4:2));
                    if(tactic==9||round%3==1)first=j%2?-off:off;
                }''')
Path("splice.cpp").write_text(s)
