#pragma once
#include "City.h"
#include <array>
namespace dps {
enum class Phase { Brief, Equip, Patrol, Pull, Meet, Reason, Papers, Tablet, Breath, Decision, Return };
enum class Action { Use, Trunk, Take, Enter, Beacon, Siren, Radio, Stop, Release, Report, Refer };
struct Driver {
    int id=0;
    double s=0,v=0,lane=0;
    int direction=1;
    bool bus()const{return id==4||id==16;}
    double halfLength() const {return bus()?6.2:2.33;}
    double dwell=0;
    bool served=false;
    bool expired() const {return id%5==1;}
    bool nervous() const {return id%3==2;}
    bool refuses() const {return nervous()&&id%4==1;}
    bool needsReferral() const {return nervous()&&(refuses()||id%4==0);}
};
struct Record {
    int shifts=0,good=0,complaints=0,rep=70;
    int rank()const{return shifts>=3&&good>=3&&rep>=75&&complaints==0?1:0;}
};
struct Service {
    const City& map;
    Phase phase=Phase::Brief;
    Record career;
    Point person,car,post;
    double yaw=0,speed=0,steer=0,fuel=55,metres=0,clock=0,brake=0;
    bool crossover=false,headlights=true,emergency=false;
    int indicator=0;
    double lid=0,spin=0;
    bool red()const{return std::fmod(clock,38.)>24.;}
    double busStop(int direction)const{return direction>0?128.:87.;}
    bool driving=false,trunk=false,kit=false,beacon=false,siren=false,call=false,rain=true;
    int target=-1,alert=0;
    double msgTime=0;
    std::array<Driver,24> cars{};
    explicit Service(const City& c):map(c) {
        post=map.at(43,15);
        person=post;
        car=map.at(49,10);
        auto d=map.at(50)-map.at(49);
        yaw=std::atan2(d.z,d.x);
        for(int i=0;i<24;i++)cars[i]={i/2+1+(i%2)*12,19.+i*34.,11.+i%4,0.,i%2?-1:1};
    }
    Point forward()const{return {std::cos(yaw),std::sin(yaw)};}
    Point actor()const{return driving?car:person;}
    Point boot()const{return car-forward()*2.2;}
    Point pos(const Driver& a)const{return map.at(a.s,a.direction*(2.5+a.lane));}
    Point dest()const{
        if(phase==Phase::Brief || phase==Phase::Return)return post;
        if(phase==Phase::Equip)return boot();
        if(target>=0)return pos(cars[target]);
        if(!driving && metres<35)return car;
        return map.at(std::min(map.length-10,map.nearest(actor())+45),5);
    }
    void message(int n){alert=n;msgTime=3;}
    bool act(Action a){
        if(a==Action::Enter && phase!=Phase::Brief && std::abs(speed)<.7 && !trunk){
            if(driving){person=car+forward().right()*1.75;speed=0;siren=false;driving=false;return true;}
            if((person-car).length()<3.8&&kit){driving=true;return true;}
        }
        if(a==Action::Trunk && !driving && phase!=Phase::Brief && (person-boot()).length()<3.1){
            trunk=!trunk;return true;
        }
        if(a==Action::Take && trunk && (person-boot()).length()<3 && !driving && phase==Phase::Equip){
            kit=true;phase=Phase::Patrol;return true;
        }
        if(a==Action::Beacon && driving){beacon=!beacon;return true;}
        if(a==Action::Siren && driving){siren=!siren;if(siren)beacon=true;return true;}
        if(a==Action::Radio && phase==Phase::Patrol && metres>=35){call=true;message(1);return true;}
        if(a==Action::Stop && phase==Phase::Patrol && kit && call && (!driving||beacon)){
            double best=53;
            for(int i=0;i<int(cars.size());++i){
                auto& v=cars[i];double dist=(pos(v)-actor()).length();
                if(!v.bus() && v.direction>0 && v.s<map.length-65 && dist<best && (!driving||v.s>map.nearest(car)+4)){
                    target=i;best=dist;
                }
            }
            if(target<0){message(2);return false;}
            phase=Phase::Pull;message(3);return true;
        }
        if(driving)return false;
        if(a==Action::Use && (person-post).length()<3){
            if(phase==Phase::Brief){phase=Phase::Equip;return true;}
            if(phase==Phase::Return && (car-post).length()<18){
                ++career.shifts;phase=Phase::Brief;call=kit=trunk=beacon=siren=false;metres=0;message(6);return true;
            }
        }
        if(target<0 || (person-pos(cars[target])).length()>4)return false;
        auto& v=cars[target];
        if(a==Action::Use){
            switch(phase){
            case Phase::Meet:phase=Phase::Reason;return true;
            case Phase::Reason:phase=Phase::Papers;return true;
            case Phase::Papers:phase=Phase::Tablet;return true;
            case Phase::Tablet:phase=v.nervous()?Phase::Breath:Phase::Decision;return true;
            case Phase::Breath:phase=Phase::Decision;return true;
            default:break;
            }
        }
        if(phase!=Phase::Decision || (a!=Action::Release&&a!=Action::Report&&a!=Action::Refer))return false;
        auto expected=v.needsReferral()?Action::Refer:v.expired()?Action::Report:Action::Release;
        if(a==expected){career.good++;career.rep=std::min(100,career.rep+3);message(4);}
        else{career.complaints++;career.rep=std::max(0,career.rep-10);message(5);}
        target=-1;phase=Phase::Return;return true;
    }
    void step(double dt,double gas,double turn,double stop,Point walk){
        dt=std::clamp(dt,0.,.05);clock+=dt;msgTime-=dt;
        lid+=std::clamp(double(trunk)-lid,-dt*1.6,dt*1.6);
        if(driving){
            steer+=(turn-steer)*std::min(1.,dt*5);
            double grip=rain?.68:1.;
            brake=stop;
            double direction=speed<0?-1.:1.;
            double mass=crossover?1575.:1390.;
            double thrust=crossover?6350.:6116.;
            double drag=speed*(68.+5.56*std::abs(speed));
            speed+=dt*((fuel>0?gas*thrust:0)-drag)/mass;
            if(stop>0)speed=direction*std::max(0.,speed*direction-dt*stop*9.5*grip);
            speed=std::clamp(speed,-6.,32.);
            yaw+=dt*speed*std::tan(steer*.51/(1+.012*speed*speed))*grip/2.7;
            Point next=car+forward()*speed*dt;
            bool hit=(next-map.at(map.nearest(next))).length()>12.5;
            for(auto& a:cars){
                auto delta=next-pos(a),axis=(map.at(a.s+1)-map.at(a.s)).unit();
                double u=std::abs(delta.x*axis.x+delta.z*axis.z),v=std::abs(delta.x*axis.z-delta.z*axis.x);
                if(u<a.halfLength()+2.1&&v<(a.bus()?2.28:1.88)&&(pos(a)-next).length()<(pos(a)-car).length())hit=true;
            }
            if(hit){speed=0;}else{car=next;spin+=speed*dt;metres+=std::abs(speed)*dt;fuel=std::max(0.,fuel-std::abs(speed)*dt*.00012);}
        }else if(walk.length()>.01){
            auto next=person+walk.unit()*dt*5.2;
            if((next-map.at(map.nearest(next))).length()<28)person=next;
        }
        for(int i=0;i<int(cars.size());++i){
            auto& v=cars[i];bool pull=i==target;
            double dist=(pos(v)-car).length();
            double gapStop=(busStop(v.direction)-v.s)*v.direction;
            bool approach=v.bus()&&!v.served&&gapStop<44&&gapStop>-2.;
            double destLane=approach?6.6:pull?6.7:(beacon&&siren&&dist<44?3.7:0.);
            v.lane+=std::clamp(destLane-v.lane,-dt*2,dt*2);
            double desired=pull?0.:(v.bus()?10.:11.+v.id%4);
            if(approach){
                desired=std::min(desired,std::sqrt(std::max(0.,gapStop*5.6)));
                if(gapStop<.5&&v.v<.7){
                    v.dwell+=dt;desired=0.;
                    if(v.dwell>6)v.served=true;
                }
            }
            double stopLine=(156.-v.s)*v.direction-v.halfLength()-2.5;
            if(red()&&stopLine>-.25 && stopLine<45)desired=std::min(desired,std::sqrt(std::max(0.,5.6*stopLine)));
            
            for(auto& b:cars){
                double gap=(b.s-v.s)*v.direction;
                if(b.direction==v.direction&&gap>0&&gap<26&&std::abs(b.lane-v.lane)<2.1)
                    desired=std::min(desired,std::max(0.,gap-v.halfLength()-b.halfLength()-1.6));
            }
            if(dist<14 && (map.nearest(car)-v.s)*v.direction>0 && std::abs((car-map.at(map.nearest(car))).length()-2.5-v.lane)<2.1)
                desired=std::min(desired,std::max(0.,dist-5.));
            v.v+=std::clamp(desired-v.v,-dt*4,dt*2.7);
            v.s+=dt*v.direction*v.v;
            if(v.s>map.length||v.s<0){
                v.s=v.s>map.length?0:map.length;
                v.dwell=0;v.served=false;
            }
            if(pull && v.v<.1&&v.lane>6.5 && phase==Phase::Pull)phase=Phase::Meet;
        }
    }
};
}
