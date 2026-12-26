from pathlib import Path
s=Path('cycles.cpp').read_text()
def replace(a,b,v):
    global s
    i=s.index(a);j=s.index(b,i)
    s=s[:i]+v+s[j:]
replace('// v7,','#include <algorithm>','// 48-puzzle v8. See README.md for input convention and settings.\n')
replace('struct Group{','struct Puzzle{','')
replace('    struct Style{','    explicit Puzzle','')
replace('        for(int i=0;i<n;i++)for(int t=0;t<n;t++){','    Board goal()', '    }\n')
replace('    int16_t local[','    struct Weights','')
s=s.replace('bool bounded=false,chosen=false; int code[MAX][MAX],policy=0;','int code[MAX][MAX];').replace('int blend=0,useReverse=1,quad=1,pairOn=1;', 'int blend=10;')
replace('        ifstream f(', '        for(int i=0;i<n;i++)for(int t=0;t<n;t++){','''        ifstream f(idx==5?"mix11_7.txt":idx==4?"../v6/a6_7.txt":"../v5/refined/phase1_7.txt");
''')
replace('            coef=tile=mode?', '            auto part=beam', '''            // Preserve the v7 sequence of window samples.
            rng();rng();int rank=0;
            active=&ensemble[3];
''')
replace('            // Diverse two-ended', '            if(ranker==1', '''            int variant=0;
            int first=j%2?0:1000;
            if(j>=2)first=(j%2?1:-1)*(j<20?25+3*j:4+(j*29)%71);
            int width=j<2?160:256+j*35;
            int model=4;
''')
replace('            int plan=13;', '            int lhs=', '''            bool repair=j>=4&&up<1000;
            bool neutral=repair&&j%3!=0;
''')
replace('                if(plan==8)','                cut=min','')
replace('                if(plan==6','                if(cadence==1)', '                width=144+(j%9)*85;\n')
replace('                if(cadence==3)','            }\n            int budget=', '')
replace('    int arg=106;', '    p.ensemble.resize(6)', '    int arg=106;\n')
s=s.replace('p.mode=1;','').replace('p.blend=10;p.policy=arm?(w==6?3:4):0;', 'p.blend=10;')
s=s.replace('int cycle=option;', 'int cycle=option;')
s=s.replace('int cadence=0;', 'int cadence=0;')
s=s.replace('for(int j=0;j<1200;j++){','for(int j=0;j<(cycle>12?240:1200);j++){')
s=s.replace('if(cycle>=7){','if(cycle>12){early=(cycle/1000)%10;cadence=cycle/10000;}\n            else if(cycle>=7){')
s=s.replace('if(p.option<0||p.option>999999)', 'if(!(p.option>=1&&p.option<=12)&&p.option!=24121&&p.option!=5121&&p.option!=4121&&p.option!=8121)')
s=s.replace('if(zero){','// Learned rejection threshold. It can prune valid improvements.\n                    if(zero){')
s=s.replace('if(choice){','// Use the fit only for ordering possible cuts within the same pass.\n                if(choice){')
s=s.replace('if(!champion.empty()&&(stall', '// Revert to the shortest verified solution after a stall.\n            if(!champion.empty()&&(stall')
Path('v8.cpp').write_text(s)
