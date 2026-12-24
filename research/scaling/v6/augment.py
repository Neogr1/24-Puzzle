from pathlib import Path
s=Path('fit.cpp').read_text().replace('constexpr int M=14000;', '''constexpr int M=42000;
int triples[1000],quad[49][10000],flags;''')
s=s.replace(' for(int i=0;i<n;i++){\n    int dirs', ''' for(int k=0;k<1000;k++){
    triples[k]=k;
    for(int a=0;a<4;a++){
        int x=0;
        for(int j=0,v=k;j<3;j++,v/=10){
            int c=v%10,p=c%3-1,q=c/3-1;
            if(a&1)p=-p;
            if(a&2)q=-q;
            x+=(c==9?9:4+p+3*q)*int(pow(10,a&1?2-j:j));
        }
        triples[k]=min(triples[k],x);
    }
 }
 for(int i=0;i<n-w;i++)if(i%w<w-1){
    int a=(i%w==0||i%w==w-2)+(i/w==0||i/w==w-2);
    for(int k=0;k<10000;k++)quad[i][k]=3200+canon[k]+(flags&2?a*10000:0);
 }
 for(int i=0;i<n;i++){
    int dirs''')
s=s.replace('add(3200+canon[','add(quad[i][')
s=s.replace(' }\n void both','''    if(flags&1)for(int i=0;i<n;i++){
        auto flip=[](int c){return c==9?9:c%3*3+c/3;};
        if(i%w<w-2)add(34000+triples[c[i]+10*c[i+1]+100*c[i+2]],sign);
        if(i<n-2*w)add(34000+triples[flip(c[i])+10*flip(c[i+w])+100*flip(c[i+2*w])],sign);
    }
 }
 void both''')
s=s.replace('for(int i=0;i<10000;i++)out<<lround(1000*vals[3200+canon[i]])<<" ";','''for(int e=0;e<3;e++)for(int i=0;i<10000;i++)out<<lround(1000*vals[3200+canon[i]+(flags&2?10000*e:0)])<<" ";
    for(int i=0;i<1000;i++)out<<lround(1000*vals[34000+triples[i]])<<" ";''')
s=s.replace('int arm=stoi(argv[2]);','int arm=stoi(argv[2]);flags=stoi(argv[3]);')
s=s.replace('rep<750000','rep<1050000').replace('model.save("a"+to_string(arm)','model.save("b"+to_string(flags)+to_string(arm)')
Path('aug.cpp').write_text(s)
