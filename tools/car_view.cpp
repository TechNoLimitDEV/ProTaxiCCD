#include "Coachwork.h"
#include <iostream>
using namespace dps::coach;
int main(){
    for(int high:{0,1}){
        Body model(high);
        auto write=[&](Part index,double x=0,double h=0,double z=0,int k=1){
            for(auto& vert:model.piece[index]){
                auto p=vert.p,n=vert.n;
                std::cout<<p.x+x<<" "<<-k*p.z-z+high*3.35<<" "<<p.y+h<<" "<<n.x<<" "<<-k*n.z<<" "<<n.y<<" "<<vert.mat<<"\n";
            }
        };
        write(Shell);write(Lid);write(Bar);
        for(int i:{-1,1})for(int j:{-1,1})write(Rim,i*model.axle,model.radius,(model.W-.105)*j,j);
    }
}
