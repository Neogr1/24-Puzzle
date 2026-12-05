#pragma once
#include "puzzle.hpp"
#include <fstream>
#include <cmath>
namespace p24 {
// Learned ordering only, never a proof bound.
struct Learned {
 int hidden=0;std::vector<float> w1,b1,w2;float b2=0;
 explicit Learned(const std::string& path){std::ifstream in(path);std::string magic;int input;if(!(in>>magic>>input>>hidden)||magic!="P24MLP1"||input!=50||hidden<1||hidden>4096)throw std::runtime_error("invalid model header");w1.resize(hidden*50);b1.resize(hidden);w2.resize(hidden);for(auto* v:{&w1,&b1,&w2})for(float& f:*v)if(!(in>>f)||!std::isfinite(f))throw std::runtime_error("invalid model weight");if(!(in>>b2)||!std::isfinite(b2))throw std::runtime_error("invalid model bias");}
 float operator()(const Board& b)const{float x[50]{};for(int p=0;p<N;p++){int tile=b[p];x[2*tile]=float(p/5-tile/5)/4;x[2*tile+1]=float(p%5-tile%5)/4;}float out=b2;for(int j=0;j<hidden;j++){float v=b1[j];for(int i=0;i<50;i++)v+=w1[j*50+i]*x[i];out+=w2[j]*std::max(0.f,v);}return std::max(0.f,out);}
};
}
