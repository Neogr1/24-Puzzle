from pathlib import Path
s=Path('small.cpp').read_text()
s=s.replace('int coef=0,tile=0,mode=0;','int coef=0,tile=0,mode=0;')
s=s.replace('int& passes)const{','int& passes){')
a=s.index('            int width=96<<');b=s.index('            ++passes;',a)
s=s[:a]+'''            // Diverse two-ended restarts. Never repeat a capped pass verbatim.
            static constexpr int mix[]={4,4,5,5,8,8,9,9,3,3,4,4};
            int variant=mix[j%12];
            int width=j<2?96:192+j*11,first=j%2?0:1000;
            if(j>=2)first=(j%2?1:-1)*(j<20?25+3*j:4+(j*29)%71);
            static constexpr int strengths[]={4,4,5,3,4,6,2,6,4,3,6,5};
            coef=tile=mode?strengths[j%12]:0;
            auto got=beam(b,width,first,0,up,variant,end,true);
'''+s[b:]
s=s.replace('for(int j=0;j<32;j++)','for(int j=0;j<100;j++)')
s=s.replace('step<500','step<4000')
s=s.replace('int span=min(len,32+int(rng()%83))','int span=min(len,24+int(rng()%99))')
s=s.replace('int width=64<<(step%4);','''int width=64<<(step%5);
            int first=step%2?0:1000;
            if(step%3)first=(step%2?1:-1)*(2+int(rng()%(span/2)));
            bool neutral=step%7==0;
            coef=tile=mode?int(rng()%4)*2:0;
            static constexpr int styles[]={0,4,5,1,8,9,3,2};
            int rank=styles[rng()%8];''')
s=s.replace('step%2?0:1000,0,span,step%4==0?0:step%4==1?5:step%4==2?4:1','first,0,span+neutral,rank')
s=s.replace('if(w<3||w>7','if(w<6||w>7').replace('arm>=10','arm>=2')
a=s.index('        p.mode=');b=s.index('        double elapsed',a)
s=s[:a]+'''        p.mode=arm;
        int passes;auto ans=p.solve(b,arm,seconds,passes);
'''+s[b:]
s=s.replace('int mode=0;', 'int mode=0;')
s=s.replace('    auto load=Clock::now();Puzzle p(w);p.tables();','    auto load=Clock::now();Puzzle p(w);p.tables();')
s=s.replace('int size=1;','int size=1;')
s=s.replace('    }\n}\n','    }\n    return 0;\n}\n') if s.endswith('    }\n}\n') else s
Path('mix.cpp').write_text(s)
