#include <iostream>
#include <fstream>
#include <string>
#include <stdexcept>
using namespace std;
int main(){
    for(int i=0;i<14;i++){
        string stem="pdb/"+to_string(i);
        ifstream raw(stem+".bin",ios::binary);
        ofstream out(stem+".2bit",ios::binary);
        unsigned packed=0;
        for(int k=0;k<5764801;k++){
            int g=raw.get();
            if(g<0||g>6||g%2)throw runtime_error("unexpected gap");
            packed|=(unsigned(g)/2)<<(2*(k%4));
            if(k%4==3||k==5764800){out.put(char(packed));packed=0;}
        }
        if(raw.get()!=EOF||!out)throw runtime_error("size");
    }
}
