#include "portfolio_epoch.hpp"
#include <iostream>
#include <stdexcept>
using namespace p24;
int main(){unsigned checks=0,restarts=0;for(int epoch:{0,1500,2500,3500})for(int stagnant=0;stagnant<=5000;stagnant+=25)for(int remaining=0;remaining<=10000;remaining+=50)for(int interval:{80,650,1300})for(bool found:{false,true})for(bool deadline:{false,true}){bool got=portfolio_epoch_due(epoch,stagnant,remaining,interval,found,deadline);bool expected=epoch&&found&&deadline&&stagnant>=epoch&&remaining>=interval&&2*remaining>=epoch;if(got!=expected)throw std::logic_error("policy mismatch");++checks;restarts+=got;}
int last=0,events=0;for(int now=500;now<10000;now+=500){if(now==1500||now==5000)last=now;if(portfolio_epoch_due(2500,now-last,10000-now,500,true,true)){++events;last=now;}}
if(events!=2)throw std::logic_error("epoch sequence");
std::cout<<"PASS policy_cases="<<checks<<" eligible="<<restarts<<" simulated_restarts="<<events<<'\n';}
