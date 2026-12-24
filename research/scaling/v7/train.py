from pathlib import Path
s=Path('../v6/average.cpp').read_text().replace('constexpr int M=14000;', '''constexpr int M=31000;
int type,mirror[16384],symbol[2][49][49];
int lane(int u,int v){
    int dir=(u>0)-(u<0)+1;
    if(type==1)return v?3:dir;
    if(type==2)return (u==0&&v)?3:dir;
    if(type==3)return u==0?(v?3:1):(v?1:dir);
    if(type==4)return (v>0)-(v<0)+1;
    return dir;
}''')
s=s.replace(' for(int r=0;r<8;r++)for(int p=0;', ''' for(int i=0;i<(1<<(2*w));i++){
    int x=0;for(int j=0;j<w;j++){int z=(i>>(j*2))&3;x=x*4+(z==3||type==4?z:2-z);}
    mirror[i]=min(i,x);
 }
 for(int r=0;r<8;r++)for(int p=0;''')
s=s.replace('distm[i][t]=', '''symbol[0][i][t]=lane(x,y);symbol[1][i][t]=lane(y,x);
        distm[i][t]=''')
s=s.replace('    Board c{};','''    Board c{};int h[7]{},v[7]{};''').replace('c[i]=i==z?', '''int x=i%w,y=i/w;
        h[y]|=(i==z?3:symbol[0][i][b[i]])<<(2*x);
        v[x]|=(i==z?3:symbol[1][i][b[i]])<<(2*y);
        c[i]=i==z?''').replace('    for(int i=0;i<n-w;i++)', '''    for(int i=0;i<w;i++){add(14000+mirror[h[i]],sign);add(14000+mirror[v[i]],sign);}
    for(int i=0;i<n-w;i++)''')
s=s.replace('i>=3200?.006', 'i>=14000?.023:i>=3200?.006')
s=s.replace(' }\n};\nstruct Trace', '''    for(int i=0;i<(1<<(2*w));i++)out<<lround(1000*vals[14000+mirror[i]])<<" ";
    out<<"\\n";
 }
};
struct Trace''')
s=s.replace('int arm=stoi(argv[2]);','int arm=stoi(argv[2]);type=stoi(argv[4]);')
s=s.replace('model.save("mean"', 'model.save("line"+to_string(type)+"_"')
Path('line.cpp').write_text(s)
