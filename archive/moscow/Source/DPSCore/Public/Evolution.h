#pragma once
#include <cmath>
#include <vector>
#include <array>

namespace presnya {
struct Vec {
    double x,y,z;
};
enum Surface { Glass, Silver, Spandrel, Frame, Lit, Roof, Stone, Total };
struct Face { Vec a,b,c,d; Surface surface; };

// Right-handed engineering coordinates, metres. See docs/Evolution.md for provenance.
struct Tower {
    static constexpr double Pi=3.141592653589793;
    static constexpr int Levels=52;
    static constexpr double Height=246, Twist=156, Plaza=10;
    double width=41, deck=226, trim=2.35;
    int bays=27;
    std::vector<Face> mesh;
    Vec ring(double u,double v,double z,double angle) const {
        double a=angle*Pi/180;
        return {u*std::cos(a)-v*std::sin(a),v*std::cos(a)+u*std::sin(a),z};
    }
    void face(Vec a, Vec b, Vec c, Vec d, Surface s) { mesh.push_back({a,b,c,d,s}); }
    Vec panel(int side,double x,double f,double outset=0) const {
        return ring(x,-width/2-outset,Plaza+(deck-Plaza)*f/Levels,side*90.-f*Twist/Levels);
    }
    void strip(int side,double l,double r,double f,double t,Surface mat,double depth=0) {
        face(panel(side,l,f,depth),panel(side,r,f,depth),panel(side,r,t,depth),panel(side,l,t,depth),mat);
    }
    void crown(int sign) {
        // Swept aluminium band continuing the edge of each of the two opposite facades.
        auto sample=[&](int i,int j) {
            double a=Pi*i/80.;
            double x=sign*((width-trim)/2*std::cos(a)+((j==1||j==2)?1:-1)*trim/2);
            double y=-width/2*std::cos(a)+((j>=2)?1:-1)*.52;
            double z=deck+(Height-deck)*std::sin(a)-((j>=2)?1.05:0);
            return ring(x,y,z,-Twist-12*std::sin(a));
        };
        for(int i=0;i<80;i++) for(int j=0;j<4;j++) {
            int k=(j+1)%4;
            auto a=sample(i,j),b=sample(i,k),c=sample(i+1,k),d=sample(i+1,j);
            if(sign>0) face(a,b,c,d,Silver); else face(d,c,b,a,Silver);
        }
    }
    explicit Tower(int lod=0) {
        double h=width/2;
        for(int s=0;s<4;s++) {
            for(int i=0;i<Levels;i++) {
                double margin=s%2==0?trim:0;
                if(margin>0) {
                    strip(s,-h,-h+margin,i,i+1,Silver);
                    strip(s,h-margin,h,i,i+1,Silver);
                }
                double start=-h+margin,step=(width-2*margin)/bays;
                if(lod>0) {
                    strip(s,start,-start,i,i+1,Glass);
                    continue;
                }
                strip(s,start,-start,i,i+.185,Spandrel);
                strip(s,start,-start,i+.185,i+.202,Frame);
                for(int j=0;j<bays;j++) {
                    double x=start+j*step;
                    auto glass=(i>1 && (i*103+s*31+j/4*13)%47<3)?Lit:Glass;
                    strip(s,x,x+.055,i+.202,i+1,Frame);
                    strip(s,x+.055,x+step,i+.202,i+1,glass);
                }
                if(margin>0) for(int j=1;j<=3;j++) {
                    for(int e:{-1,1}) {
                        double x=e*(h-j*margin/4);
                        strip(s,x-.014,x+.014,i,i+1,Frame,.012);
                    }
                }
            }
            auto q=[&](double x,double z) { return ring(x,-h,z,90.*s); };
            for(int i=0;i<bays;i++) {
                double x=-h+i*width/bays;
                face(q(x,0),q(x+.095,0),q(x+.095,Plaza),q(x,Plaza),Silver);
                face(q(x+.095,0),q(x+width/bays,0),q(x+width/bays,Plaza),q(x+.095,Plaza),Glass);
            }
        }
        face(panel(0,-h,Levels),panel(1,-h,Levels),panel(2,-h,Levels),panel(3,-h,Levels),Roof);
        crown(1); crown(-1);
    }
};
}
