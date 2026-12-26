from pathlib import Path
s=Path('predict.cpp').read_text()
s=s.replace('int w,n,option=0;', 'int w,n,option=0,early=0;')
s=s.replace('int choice=option%10,walk=(option/10)%10,ranker=option/100;', '''int choice=option%10,walk=(option/10)%10,ranker=(option/100)%10;early=option/1000;''')
s=s.replace('root.score=initScore(root,rank);','''int zero=0;
        if(early&&upper<500&&blend==10){
            Node home{goal(),uint8_t(n-1)};zero=initScore(home,rank);
        }
        root.score=initScore(root,rank);''')
s=s.replace('                    slots[slot]=int(keys.size());','''                    if(zero){
                        int left=upper-depth-2;
                        int bound=left*(active==&ensemble[5]?7850:7900);
                        int tol=early==1?50000:early==2?30000:early==3?15000:early==4?5000:early==5?-5000:early==6?16000:early==7?8000:early==8?0:20000;
                        if(early>=6)bound-=(left>70?(left-70)*500:0);
                        if(c.score-zero>bound+max(tol,16000-left*800))continue;
                    }
                    slots[slot]=int(keys.size());''')
s=s.replace('p.option>399','p.option>9999')
Path('limit.cpp').write_text(s)
