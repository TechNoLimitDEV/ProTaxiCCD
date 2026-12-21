#include "Evolution.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#include <cassert>
int main(int argc,char**) {
    using namespace presnya;
    Tower t(argc>1);
    int n=0;
    double top=0;
    std::cout << std::setprecision(10);
    for(const auto& f:t.mesh) {
        std::cout<<"usemtl m"<<int(f.surface)<<"\n";
        for(auto v:{f.a,f.b,f.c,f.d}) {
            top=std::max(top,v.z);
            assert(std::isfinite(v.x+v.y+v.z) && v.z>=0 && v.z<=Tower::Height);
            std::cout<<"v "<<v.x<<" "<<v.y<<" "<<v.z<<"\n";
        }
        std::cout<<"f "<<n+1<<" "<<n+2<<" "<<n+3<<" "<<n+4<<"\n";
        n+=4;
    }
    assert(std::abs(top-246)<1e-6);
    auto a=t.panel(0,0,0),b=t.panel(0,0,Tower::Levels);
    assert(std::abs(std::atan2(a.x*b.y-a.y*b.x,a.x*b.x+a.y*b.y)*180/Tower::Pi+156)<1e-6);
    std::cerr<<t.mesh.size()*2<<" triangles, "<<top<<" m\n";
}
