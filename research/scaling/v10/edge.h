inline int extra(int i,int j,int t,int u){
    int ax=i/7,ay=i%7,bx=j/7,by=j%7,tx=t/7,ty=t%7,ux=u/7,uy=u%7;
    if(ax==bx)swap(ax,ay),swap(bx,by),swap(tx,ty),swap(ux,uy);
    if(ax>bx)swap(ax,bx),swap(tx,ux),swap(ty,uy);
    auto K=[](int a,int b,int c,int d){auto C=[](int x){return clamp(x,-2,2)+2;};return ((C(a)*5+C(b))*5+C(c))*5+C(d);};
    int a=tx-ax,b=bx-ux,c=ty-ay,d=uy-ay;
    if(ax==0||bx==6){
        if(bx==6)swap(a,b),swap(c,d);
        return min(K(a,c,b,d),K(a,-c,b,-d))+(ay==0||ay==6?625:0);
    }
    if(ay==0||ay==6){
        if(ay==6)c=-c,d=-d;
        return 1250+min(K(a,c,b,d),K(b,d,a,c));
    }
    if(ay==1||ay==5){
        if(ay==5)c=-c,d=-d;
        return 1875+min(K(a,c,b,d),K(b,d,a,c));
    }
    return 2500+min({K(a,c,b,d),K(a,-c,b,-d),K(b,d,a,c),K(b,-d,a,-c)});
}
