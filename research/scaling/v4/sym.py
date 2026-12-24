from pathlib import Path
s=Path('small.cpp').read_text().replace('Board b;uint8_t z','Board b;uint8_t z').replace('uint64_t hash;int score;','uint64_t hash;int score;Board pos;')
s=s.replace('int coef=0,tile=0,mode=0;', 'int coef=0,tile=0,mode=0,invWeight=0;')
s=s.replace('return 10*score+coef*(ep/2)+tile*et;', '''auto invb=inv(b);
        int rev=0;
        for(int i=0;i<n;i++)if(i!=b[z])rev+=extra(i,invb[i],b[z],invb);
        return 10*score+coef*(ep/2)+tile*et+invWeight*(rev/2);''')
s=s.replace('return a.score+10*score+diff;', '''if(invWeight){
            int h=a.b[z];
            diff+=invWeight*(extra(t,z,h,c.pos)-extra(t,q,h,a.pos));
        }
        return a.score+10*score+diff;''')
s=s.replace('root.score=priority','root.pos=inv(b);root.score=priority').replace('a.b=inv(a.b);a.z=z;','swap(a.b,a.pos);a.z=z;')
s=s.replace('c.score=update(a,c,rank);','c.pos[t]=z;c.pos[h]=q;c.score=update(a,c,rank);')
s=s.replace('mode<5?mix[j%12]:0','mode<6?mix[j%12]:0')
a=s.index('        p.mode=');b=s.index('        int passes;auto',a)
s=s[:a]+'''        p.mode=arm;p.coef=(int[]){2,3,4,1,2,0,3,5,7,4}[arm];
        p.tile=(int[]){4,6,8,2,4,4,6,10,14,8}[arm];
        p.invWeight=p.tile-p.coef;
'''+s[b:]
Path('sym.cpp').write_text(s)
