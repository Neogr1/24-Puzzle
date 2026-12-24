from pathlib import Path
s=Path('../v5/learn.cpp').read_text()
s=s.replace('int main(int argc,char**argv){','''int main(int argc,char**argv){
 int arm=stoi(argv[2]);''')
s=s.replace('rep<550000','rep<750000')
s=s.replace('    if(rng()%2)swap', '''    if(arm&2){d=max(d,12+int(rng()%(len-11)));s=rng()%(len-d+1);v=s+d;}
    if(rng()%2)swap''')
s=s.replace('int k=1+rng()%min(15,d-1);','int k=1+rng()%min(arm&4?38:15,d-1);')
s=s.replace('bool logit=rep%5!=0;','''bool logit=rep%5>=(arm&4?3:1);
    int tries=logit&&(arm&1)?(rep%3?5:1):1;
    double best=1e50;Board hard{};int hz=0;
    for(int r=0;r<tries;r++){
    neg=rel(s);z=t.z[s];last=t.z[s+dir];''')
s=s.replace('    model.both(pos,','''    if(tries==1){hard=neg;hz=z;break;}
    model.both(neg,z,1);double score=0;
    for(int i:model.ids){
        score+=model.vals[i]*model.feat[i];model.feat[i]=0;model.hit[i]=false;
    }
    model.ids.clear();
    if(score<best)best=score,hard=neg,hz=z;
    }
    neg=hard;z=hz;
    model.both(pos,''')
s=s.replace('model.save("lut"+to_string(w)','model.save("a"+to_string(arm)+"_"+to_string(w)')
Path('fit.cpp').write_text(s)
