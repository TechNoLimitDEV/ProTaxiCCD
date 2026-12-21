#include "Service.h"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace dps;
int main(){
    City c;std::ifstream input("Content/World/Presnya.dps");
    bool loaded=c.read(input);assert(loaded && c.blocks.size()>2500 && c.pins.size()>3000);
    for(double n=1;n<c.length;n+=5)assert(std::abs(c.nearest(c.at(n))-n)<.001);
    for(int id:{1,2,3,5,8,9}){
        Service s(c);
        auto go=[&](Action a){bool ok=s.act(a);assert(ok);};
        assert(!s.act(Action::Stop));
        go(Action::Use);s.person=s.boot();go(Action::Trunk);go(Action::Take);
        assert(!s.act(Action::Enter));go(Action::Trunk);go(Action::Enter);
        go(Action::Beacon);go(Action::Siren);
        for(int i=0;i<300;i++)s.step(.02,1,0,0,{});
        assert(s.metres>=35);
        go(Action::Radio);
        for(auto& a:s.cars)a.s=400;
        s.cars[id-1].id=id;s.cars[id-1].s=c.nearest(s.car)+20;s.cars[id-1].direction=1;
        go(Action::Stop);assert(s.target==id-1);
        for(int i=0;i<250;i++)s.step(.02,0,0,1,{});
        go(Action::Enter);
        assert(s.phase==Phase::Meet && !s.act(Action::Report));
        s.person=s.dest();
        for(int i=0;i<4;i++)go(Action::Use);
        if(id==2||id==5||id==8)go(Action::Use);
        go(id==5||id==8?Action::Refer:(id==1||id==9)?Action::Report:Action::Release);
        assert(s.career.good==(id!=9) && s.career.complaints==(id==9));
        s.person=s.post;s.car=c.at(49,10);go(Action::Use);
        assert(s.career.shifts==1);
    }
    std::cout<<c.blocks.size()<<" footprints, "<<c.length<<" m, 6 scenarios passed\n";
}
