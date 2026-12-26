#include <bits/stdc++.h>
using namespace std;
int main(){
    const int n=282475249;
    for(int i=0;i<3;i++){
        string stem="pdb/"+to_string(i);
        vector<uint8_t> raw(n),bits((n+3)/4);
        vector<uint32_t> eight;
        ifstream in(stem+".bin",ios::binary);
        if(!in.read((char*)raw.data(),n)||in.peek()!=EOF)return 1;
        for(int k=0;k<n;k++){
            int v=raw[k];assert(v<=8&&v%2==0);
            if(v==8)eight.push_back(k);
            bits[k>>2]|=min(3,v/2)<<(2*(k&3));
        }
        ofstream out(stem+".packed",ios::binary);
        out.write((char*)bits.data(),bits.size());
        out.write((char*)eight.data(),4*eight.size());
        out.close();if(!out)return 2;
        cout<<i<<" exceptions "<<eight.size()<<" bytes "<<bits.size()+4*eight.size()<<endl;
    }
}
