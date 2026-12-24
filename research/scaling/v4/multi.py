from pathlib import Path
s=Path('engine.cpp').read_text()
s=s.replace('int width=96<<min(j/2,4);','int width=96<<min(j/2,4);')
a=s.index('            const int mix[]');b=s.index('            ++passes;',a)
s=s[:a]+'''            const int mix[]={4,4,5,5,8,8,9,9,3,3,4,4};
            int variant=mix[j%12];
            int period=0,first=j%2?0:1000;
            if(j>=2){
                switch(arm){
                    case 1: period=16+(j*17)%50;first=j%2?0:period;break;
                    case 2: first=(j%2?1:-1)*(5+7*j);break;
                    case 3: first=(j%2?1:-1)*(3+j%9);break;
                    case 4: first=(j%2?1:-1)*(22+3*j);period=32;break;
                    case 5: first=(j%2?1:-1)*(25+3*j);width=192+j*11;break;
                    case 6: first=(j%2?1:-1)*(5+j%20);width=192+j*11;break;
                    case 7: first=(j%2?1:-1)*(20+3*j);width=80+j*3;break;
                }
            }
            auto got=beam(b,width,first,period,up,variant,end,true);
'''+s[b:]
s=s.replace('step%3?0:1','step%4==0?0:step%4==1?5:step%4==2?4:1')
Path('multi.cpp').write_text(s)
