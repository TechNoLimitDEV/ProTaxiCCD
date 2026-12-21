#include "Service.h"
#include "ElectricBus.h"
#include <cassert>
#include <fstream>
#include <iostream>
int main(){
    dps::coach::ElectricBus coach;
    for(auto& p:coach.piece)for(auto& v:p)assert(std::isfinite(v.p.length()) && v.n.length()>.99);
    dps::City c;std::ifstream input("Content/World/Presnya.dps");assert(c.read(input));
    dps::Service s(c);
    int board=0;
    for(int n=0;n<2400;n++){
        s.step(.02,0,0,0,{});
        for(auto& v:s.cars)if(v.bus()&&v.v<.2&&v.lane>6)board++;
    }
    assert(board>=200);
    std::cout<<board<<" stationary bus frames at stop\n";
}
