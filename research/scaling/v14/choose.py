from pathlib import Path
s=Path('../v11/v11.cpp').read_text().replace('struct Puzzle{','''struct Puzzle{
    int mode=0;
    unordered_set<string> starts;
    int repeats=0,roots=0;''').replace('p.option=stoi(argv[3]);','p.option=5;p.mode=stoi(argv[3]);')
s=s.replace('Answer ans;passes=0;', 'starts.clear();roots=repeats=0;Answer ans;passes=0;')
s=s.replace('        Answer out;', '''        Answer out;
        if(startZ>=0){
            string key((const char*)b.data(),49);
            key+=char(startZ);roots++;
            if(!starts.insert(key).second){
                repeats++;
                if(mode==1)return out;
                if(mode==2)first=first?0:1000;
                if(mode==3)first=(first?1:-1)*(8+upper/4);
                if(mode==4)width=64;
            }
            if(mode>=5){
                int arm=mode%10;
                if(mode<10||mode>=20)width=max(16,width/(arm==5?2:arm==6?4:arm==7?8:arm==8?12:16));
                if(mode>=10&&roots%3){
                    int split=mode>=20?4+roots*29%max(1,upper/2):arm==0?upper/2:arm==1?upper/4:arm==2?8:arm==3?16:4+roots*29%max(1,upper/2);
                    first=first?split:-split;
                }
            }
        }''')
s=s.replace('pre,path','pre,roots,repeats,path').replace('<<ans.path<<endl;',"<<p.roots<<','<<p.repeats<<','<<ans.path<<endl;")
Path('choose.cpp').write_text(s)
