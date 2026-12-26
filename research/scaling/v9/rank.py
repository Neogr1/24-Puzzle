exec(open('adapt.py').read().split("s=s.replace('            if(int(keys")[0])
s=s.replace('"../v8/mix11_7.txt"','("dist"+to_string(option%10)+".txt")')
s=s.replace('if(int(keys.size())>width){','''int take=option>=10&&upper-depth<82&&startZ>=0?width/3:width;
            if(int(keys.size())>take){''').replace('keys.begin()+width,keys.end(),cmp);keys.resize(width);','keys.begin()+take,keys.end(),cmp);keys.resize(take);')
Path('rank.cpp').write_text(s)
