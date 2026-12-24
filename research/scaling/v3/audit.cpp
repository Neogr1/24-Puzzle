#define main solver_entry
#include "fast.cpp"
#undef main
int main(){
    mt19937 r(1472);
    for(int w:{4,5,6,7}){
        Puzzle p(w);Board b=p.goal();int count=0;
        for(int i=0;i<10000;i++){
            shuffle(b.begin(),b.begin()+p.n,r);
            int z=r()%p.n;
            for(int q:p.adj[z])if(q>=0){
                Node a{},c{};a.b=b;a.z=z;c.b=b;c.z=q;
                swap(c.b[z],c.b[q]);
                for(int rank:{0,1,2,6,7}){
                    a.score=p.priority(a.b,z,rank);
                    if(p.update(a,c,rank)!=p.priority(c.b,q,rank))return 1;
                    count++;
                }
            }
        }
        cout<<w<<" passed "<<count<<endl;
    }
}
