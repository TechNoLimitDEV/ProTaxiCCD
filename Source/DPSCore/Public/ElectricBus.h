#pragma once
#include "Coachwork.h"
namespace dps::coach {
// Original urban electric bus. Dimensions from the KAMAZ-6282 reference sheet.
struct ElectricBus : Body {
    ElectricBus():Body(Blank{}){
        // A continuous rounded body section wraps from glazing into the end caps.
        auto body=[](double t,double h){
            double s=std::sin(t),c=std::cos(t);
            double shrink=.135*sq(sat((h-2.55)/.43))+.056*sq(sat((.52-h)/.25));
            return V{(6.2-shrink)*std::copysign(std::pow(std::abs(c),.23),c),h,
                     (1.275-shrink)*std::copysign(std::pow(std::abs(s),.29),s)};
        };
        auto zone=[&](double bottom,double top,Finish color){
            patch(112,3,color,[&](double u,double v){return body(u*tau,blend(bottom,top,v));});
        };
        zone(.28,.36,Marine);zone(.36,1.08,Transit);zone(1.08,1.105,Chrome);
        zone(1.105,2.50,Window);zone(2.50,2.78,Black);zone(2.78,2.98,Transit);
        prism({0,2.935,0},{11.36,.1,2.29},Transit);
        for(double x:{-3.63,-1.23,1.17,3.57}){
            prism({x,3.08,0},{2.36,.36,2.11},Marine);
            for(int k:{-1,1})prism({x,3.092,k*1.065},{2.362,.295,.043},Transit);
        }
        for(int k:{-1,1}){
            for(double x=-4.4;x<4.8;x+=1.51){
                prism({x,1.845,k*1.278},{.079,1.46,.019},Seam);
                prism({x,2.41,k*1.279},{1.51,.031,.015},Alloy);
                prism({x,.57,k*1.278},{.032,.702,.009},Marine);
                prism({x+.1,.505,k*1.291},{.126,.067,.017},Marker);
            }
            for(double x:{-2.98,2.98}){
                patch(28,1,Black,[&](double u,double v){
                    double a=u*tau/2,r=.59-.106*v;
                    return V{x+r*std::cos(a),.48+r*std::sin(a),k*1.292};
                });
            }
            // Two-part front windscreen, side mirrors and LED units.
            prism({5.86,2.46,k*1.334},{.25,.056,.441},Black);
            oval({5.85,2.17,k*1.516},{.105,.298,.114},Black);
            for(int end:{-1,1}){
                oval({end*6.185,.74,k*.93},{.082,.182,.239},Seam);
                for(double x:{.82,.973})oval({end*6.249,.752,k*x},{.025,.083,.061},end>0?Head:Led);
                prism({end*6.235,.617,k*.895},{.047,.03,.29},end>0?Head:Brake);
            }
        }
        for(double x:{-4.72,.0,4.72}){
            double span=x==0?1.30:1.20;
            prism({x,1.41,1.299},{span+.067,2.19,.052},Black);
            for(int k:{-1,1}){
                prism({x+k*span*.25,1.435,1.332},{span*.5-.062,2.027,.023},Window);
                prism({x+k*.059,1.365,1.356},{.026,1.418,.02},Chrome);
                prism({x+k*span*.25,.398,1.342},{span*.5-.06,.04,.02},Marker);
            }
        }
        for(int e:{-1,1}){
            prism({e*6.19,2.53,0},{.067,.345,1.91},Black);
            for(int j=0;j<20;j++)for(int k=0;k<4;k++){
                if(((j*19+5*k)%9)<4)prism({e*6.226,2.475+k*.041,(j-10)*.057},{.012,.024,.036},Display);
            }
            prism({e*6.194,.456,0},{.05,.156,.52},WhiteType);
        }
        prism({6.19,1.651,0},{.035,1.503,.043},Black);
        for(int j=0;j<7;j++)prism({-6.208,.594+.059*j,0},{.046,.028,1.13},Seam);
        // Charging arm folded for travel.
        prism({3.62,3.214,0},{1.64,.077,1.54},Alloy);
        for(double z:{-.39,.39})prism({3.66,3.229,z},{1.58,.054,.096},Black);
        low=true;
        tyre();
    }
};
}
