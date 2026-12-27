    struct Entry{int8_t feature,left,right;float value;};
    #include "tables.inc"
    template<size_t N> static float infer(const Entry (&forest)[N][16],const Stats& x){
        float val=0;
        for(auto& tree:forest){
            auto e=tree[0];
            while(e.feature>=0)e=tree[x[e.feature]<=e.value?e.left:e.right];
            val+=e.value;
        }
        return val;
    }
    double quality(const Stats& x,int v){
        float gain=infer(tree0,x);
        if(v==1)return gain;
        if(v==2)return gain-.4*infer(tree1,x);
        if(v==3)return gain-infer(tree1,x);
        if(v==4)return infer(tree2,x);
        if(v==5)return infer(tree2,x)-.25*infer(tree1,x);
        if(v==6)return gain+.5*infer(tree2,x)-.25*infer(tree1,x);
        return gain+.4*infer(tree1,x);
    }
