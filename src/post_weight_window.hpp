#pragma once
#include <cmath>
namespace p24 {
// Zero end means fixed for the entire post-incumbent phase.
inline bool post_weight_active(double fixed,bool found,double elapsed,double until){
    return found&&fixed>0&&(until==0||elapsed<until);
}
inline bool valid_post_window(double fixed,double until,double budget){
    return std::isfinite(until)&&until>=0&&(until==0||(fixed>0&&std::isfinite(budget)&&until<budget));
}
}
