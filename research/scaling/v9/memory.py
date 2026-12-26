from pathlib import Path
s=Path('cascade.cpp').read_text()
s=s.replace('int rule=option%10;', 'int rule=option%20;')
s=s.replace('if(option>=10&&early<6', 'if(option%20>=10&&early<6')
s=s.replace('string champion;', '''string champion;
        unordered_set<uint64_t> tried;
        int method=option/20;''')
s=s.replace('            auto got=beam(rel,width,first,0,budget,variant,end,true,z);','''            if(repair&&method){
                // This cache is an approximate scheduling device only.
                int bucket=method==1?width/180:method==2?width/400:method==3?0:width/260;
                uint64_t setting=((first!=0)*16+model)*1024+budget;
                setting=setting*128+(method==4?early:0)*10+bucket;
                uint64_t id=hash(rel,z)^(setting*0x9e3779b97f4a7c15ULL);
                if(!tried.insert(id).second)continue;
            }
            auto got=beam(rel,width,first,0,budget,variant,end,true,z);''')
s=s.replace('j<(cycle>12?240:1200)', 'j<(method?3600:1200)')
Path("memory.cpp").write_text(s)
