from pathlib import Path
s=Path('learn.cpp').read_text().replace('int main(int argc,char**argv){','int main(int argc,char**argv){ int phase=stoi(argv[2]);')
s=s.replace('int d=12+rng()%(len-11),s=rng()%(len-d+1),v=s+d,dir=1;', '''int top=w==6?65:110;
    int d=12+rng()%(len-11);
    if(phase==1)d=8+rng()%(min(top,len)-7);
    if(phase==2)d=min(len,top)+rng()%(1+max(0,len-top));
    if(phase==2&&len<top)continue;
    int s=rng()%(len-d+1),v=s+d,dir=1;''').replace('rep<550000','rep<650000').replace('model.save("lut"+','model.save("phase"+to_string(phase)+"_"+')
s=s.replace('bool logit=rep%5!=0;', 'bool logit=(phase==3?true:rep%5!=0);')
Path('phasefit.cpp').write_text(s)
