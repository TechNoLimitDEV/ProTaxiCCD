// End-to-end simulation with continuous movement, ordinary traffic and no injected drivers.
#include "Service.h"
#include <iostream>
#include <fstream>
#include <cassert>
using namespace dps;
int main(){
    City city;
    std::ifstream in("Content/World/Presnya.dps");
    if(!city.read(in))return 1;
    Service s(city);
    auto walk=[&](Point goal){
        for(int i=0;i<1400&&(goal-s.person).length()>.5;i++)s.step(.02,0,0,0,goal-s.person);
        assert((goal-s.person).length()<.55);
    };
    auto use=[&](Action a){if(!s.act(a)){std::cerr<<"phase "<<int(s.phase)<<" action "<<int(a)<<"\n";std::abort();}};
    use(Action::Use);
    walk(s.boot());
    use(Action::Trunk);use(Action::Take);use(Action::Trunk);use(Action::Enter);
    for(int i=0;i<240;i++)s.step(.02,1,0,0,{});
    std::cerr<<"Travel "<<s.metres<<" m\n";use(Action::Radio);use(Action::Beacon);
    for(int i=0;i<900&&s.target<0;i++){
        s.act(Action::Stop);
        s.step(.02,0,0,1,{});
    }
    assert(s.target>=0);
    for(int i=0;i<300;i++)s.step(.02,0,0,1,{});
    use(Action::Enter);
    assert(s.phase==Phase::Meet);
    std::cout<<"Followed a passing vehicle. Walk "<<(s.dest()-s.person).length()<<" m\n";
    walk(s.dest());
    while(s.phase!=Phase::Decision)use(Action::Use);
    auto d=s.cars[s.target];
    use(d.needsReferral()?Action::Refer:d.expired()?Action::Report:Action::Release);
    assert(s.career.good==1);
    walk(s.boot());use(Action::Enter);
    for(int i=0;i<1000&&city.nearest(s.car)>50;i++){
        double gas=s.speed< -4?0:-1;
        s.step(.02,gas,0,0,{});
    }
    for(int i=0;i<70;i++)s.step(.02,0,0,1,{});
    use(Action::Enter);walk(s.post);use(Action::Use);
    assert(s.career.shifts==1);
    std::cout<<"Completed return and report in "<<s.clock<<" simulated seconds\n";
}
