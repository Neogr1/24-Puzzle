#pragma once
#include <cmath>
namespace p24 {
inline bool valid_warm_stall(double stall,double cutoff,double weight){return std::isfinite(stall)&&stall>=0&&(stall==0||(weight>0&&cutoff>stall));}
struct WarmStall {
 bool retired=false;
 bool active(double now,double last,double stall){
  if(stall>0&&last>=0&&now-last>=stall)retired=true;
  return !retired;
 }
};
}
