from packed import *
for name,x in [('plain',instrument(v9)),('tag',pack(instrument(v9)))]:
    s=x.replace('j<1200','j<64').replace('if(!ans.path.empty()&&int(ans.path.size())>lb)polish(b,ans,end,passes);','')
    Path(name+'.cpp').write_text(s)
