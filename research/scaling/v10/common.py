from pathlib import Path
v9=Path('../v9/v9.cpp').read_text().replace('"dist7.txt"','"../v9/dist7.txt"').replace('p.option!=63','p.option<0||p.option>9999')
def instrument(s):
    s=s.replace('struct Puzzle{','struct Puzzle{\n    int step[5]{};').replace('        Answer ans;passes=0;', '        Answer ans;passes=0; fill_n(step,5,0);')
    s=s.replace('            if(Clock::now()>=end||(!ans.path.empty()', '''            if(j==1||j==4||j==24||j==96)step[j==1?0:j==4?1:j==24?2:3]=champion.size();
            if(Clock::now()>=end||(!ans.path.empty()''')
    s=s.replace('        ans.path=champion;\n        if(!ans.path.empty()', '        ans.path=champion;step[4]=champion.size();\n        if(!ans.path.empty()')
    s=s.replace('rss_kib,path','rss_kib,first,four,block,ninety,pre,path').replace('<<ans.path<<','<<p.step[0]<<","<<p.step[1]<<","<<p.step[2]<<","<<p.step[3]<<","<<p.step[4]<<","<<ans.path<<')
    return s
if __name__=='__main__':Path('base.cpp').write_text(instrument(v9))
