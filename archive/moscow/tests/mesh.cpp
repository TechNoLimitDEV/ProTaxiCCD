#include "Coachwork.h"
#include <iostream>
#include <cassert>
int main(){
    using namespace dps::coach;
    for(int high:{0,1})for(int low:{0,1}){
        Body body(high,true,low);
        size_t total=0;
        for(auto& part:body.piece){
            assert(!part.empty() && part.size()%3==0);
            for(auto& v:part){
                assert(std::isfinite(v.p.length()) && v.p.length()<3);
                assert(std::abs(v.n.length()-1.)<1e-6);
            }
            total+=part.size()/3;
        }
        std::cout<<(high?"SUV":"Liftback")<<" LOD "<<low<<" faces "<<total<<" + three wheel instances\n";
    }
}
