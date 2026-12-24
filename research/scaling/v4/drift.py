from pathlib import Path
s=Path('multi.cpp').read_text()
a=s.index('            const int mix[]');b=s.index('            ++passes;',a)
s=s[:a]+'''            const int mix[]={4,4,5,5,8,8,9,9,3,3,4,4};
            int variant=mix[j%12];
            int first=j%2?0:1000;
            if(j>=4)first=(j%2?1:-1)*(3+(j*19)%53);
            if(j>9)width=512+j*37;
            auto got=beam(b,width,first,0,up,variant,end,true);
'''+s[b:]
s=s.replace('int& passes)const{\n        mt19937 rng(131);','int& passes,int arm)const{\n        mt19937 rng(131);')
s=s.replace('polish(b,ans,end,passes);','polish(b,ans,end,passes,arm);').replace('step<500','step<3000')
s=s.replace('int span=min(len,32+int(rng()%83))','''int span=min(len,arm<2?32+int(rng()%83):arm<4?16+int(rng()%54):arm<6?18+int(rng()%104):50+int(rng()%122))''')
s=s.replace('if(sample==0&&step%3==0)i=len-span;', '''if(sample==0&&step%3==0)i=len-span;
                if(sample==1&&step%3==1)i=0;''')
s=s.replace('int width=64<<(step%4);','''int width=64<<(step%4);
            bool neutral=(arm%2==1 && rng()%4==0);
            int first=step%2?0:1000;
            if(arm>=4&&step%3)first=(step%2?1:-1)*(2+rng()%(span/2));
            int rank=step%4==0?0:step%4==1?5:step%4==2?4:1;
            if(arm>=4)rank=(int[]){0,4,5,1,8,9,3,2}[rng()%8];''')
s=s.replace('step%2?0:1000,0,span,step%4==0?0:step%4==1?5:step%4==2?4:1','first,0,span+neutral,rank')
s=s.replace('int(seconds*480)','int(seconds*680)')
Path('drift.cpp').write_text(s)
