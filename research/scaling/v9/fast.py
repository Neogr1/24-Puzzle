from pathlib import Path
def fast(s):
    s=s.replace('    int delta(', '    __attribute__((always_inline)) inline int delta(')
    s=s.replace('v+=around(c.pos,t,h)-around(a.pos,t,h);','''// Clipped pair features cannot change beyond offset 2 on the moving axis.
            int ta=m<2?t/w:t%w,za=m<2?z/w:z%w,qa=m<2?q/w:q%w;
            if(abs(2*ta-za-qa)<5)v+=around(c.pos,t,h)-around(a.pos,t,h);''')
    s=s.replace('c.d[t]=code[t][z];','c.d[t]=code[t][z];if(c.d[t]!=a.d[t])')
    s=s.replace('cur.clear();cur.reserve(width);cur.push_back(root);','''cur.resize(width*4);cur[0]=root;
        vector<int> order{0};order.reserve(width);''')
    s=s.replace('upper-1&&!cur.empty()', 'upper-1&&!order.empty()')
    s=s.replace('for(auto& a:cur){','for(int at:order){auto& a=cur[at];')
    s=s.replace('cur.clear();','order.clear();cur.swap(next);')
    s=s.replace('cur.push_back(next[k.index]);auto& a=cur.back();','order.push_back(k.index);auto& a=cur[k.index];')
    return s
if __name__=='__main__':
    for name,fn in [('orig',lambda x:x),('fast',fast)]:
        s=fn(Path('escape.cpp').read_text())
        s=s.replace('j<(cycle>12?240:1200)','j<85').replace('if(!ans.path.empty()&&int(ans.path.size())>lb)polish(b,ans,end,passes);','')
        Path(name+'.cpp').write_text(s)
