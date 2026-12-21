#pragma once
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <initializer_list>
#include <utility>

// Authoring coordinates in metres. +X nose, +Y up, +Z right.
// Geometry is independent of raylib and Unreal, including the moving assemblies.
namespace dps::coach {
constexpr double tau=6.283185307179586;
struct V {
    double x,y,z;
    V operator+(V v)const{return {x+v.x,y+v.y,z+v.z};}
    V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
    V operator*(double k)const{return {x*k,y*k,z*k};}
    V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    double length()const{return std::sqrt(x*x+y*y+z*z);}
    V unit()const{return *this*(1/std::max(length(),1e-25));}
};
enum Finish {Enamel, Window, Cobalt, Seam, Chrome, Tyre, Alloy, Brake, Tail, Led, Head, TurnL, TurnR, RedBar, BlueBar, WhiteType, Black, Marker, Transit, Marine, Display, Count};
enum Part {Shell, Lid, Rim, Bar, Parts};
struct Vertex {V p,n;Finish mat;};
struct Body {
    std::array<std::vector<Vertex>,Parts> piece;
    bool high,police,low;
    double L,W,axle,radius,sill,roof,hinge;
    Part part=Shell;
    static double blend(double a,double b,double t){return a+(b-a)*t;}
    static double sat(double x){return std::clamp(x,0.,1.);}
    static double sq(double x){return x*x;}
    static double curve(double x,std::initializer_list<std::pair<double,double>> keys){
        auto a=keys.begin(),b=keys.end()-1;
        if(x<=a->first)return a->second;
        if(x>=b->first)return b->second;
        auto tangent=[&](auto it){
            auto slope=[](auto l,auto r){return (r->second-l->second)/(r->first-l->first);};
            if(it==a)return slope(it,it+1);
            if(it==b)return slope(it-1,it);
            double j=slope(it-1,it),k=slope(it,it+1);
            return j*k<=0?0.:2*j*k/(j+k);
        };
        auto r=a+1;while(r->first<x)++r;
        auto l=r-1;
        double h=r->first-l->first,t=(x-l->first)/h;
        return blend(l->second,r->second,t*t*(3-2*t))+h*t*(1-t)*((1-t)*tangent(l)-t*tangent(r));
    }
    V soften(V p)const{
        if(part==Rim||part==Bar)return p;
        // Round plan corners and bumper break lines, preserving seams across material islands.
        double x=std::abs(p.x),z=std::abs(p.z);
        double corner=sq(sat((x-(L-.47))/.55))*sq(sat((z-.39)/.438));
        double end=sq(sat((x-L+.32)/.43));
        double brow=sq(sat((p.y-(p.x<0?.84:.64))/.24));
        double toe=sq(sat((.40-p.y)/.22));
        p.x-=std::copysign(.115*corner+end*(.092*brow+.066*toe),p.x);
        p.z-=std::copysign(.043*corner,p.z);
        p.y-=.036*corner+.035*end*brow;
        return p;
    }
    template<class F> void patch(int nx,int ny,Finish m,F raw){
        auto fn=[&](double u,double v){return soften(raw(u,v));};
        auto& dst=piece[part];
        std::vector<Vertex> row(nx+1);
        for(int j=0;j<=ny;j++){
            Vertex tl{},bl{};
            for(int i=0;i<=nx;i++){
                double u=double(i)/nx,v=double(j)/ny,h=.00001;
                auto p=fn(u,v),dx=fn(sat(u+h),v)-fn(sat(u-h),v),dy=fn(u,sat(v+h))-fn(u,sat(v-h));
                V n=dx.cross(dy).unit();
                Vertex a={p,n,m},b=row[i];
                if(j&&i){
                    auto triangle=[&](Vertex r,Vertex s,Vertex t){
                        V normal=(s.p-r.p).cross(t.p-r.p);
                        if(normal.length()<1.e-10)return;
                        for(auto k:{r,s,t}){if(k.n.length()<.8)k.n=normal.unit();dst.push_back(k);}
                    };
                    triangle(tl,b,a);triangle(tl,a,bl);
                }
                row[i]=a;tl=b;bl=a;
            }
        }
    }
    void quad(V a,V b,V c,V d,Finish m){
        patch(1,1,m,[&](double u,double v){return (a*(1-u)+b*u)*(1-v)+(d*(1-u)+c*u)*v;});
    }
    void prism(V p,V size,Finish m){
        V a{size.x*.5,0,0},b{0,size.y*.5,0},c{0,0,size.z*.5};
        for(int k:{-1,1}){
            auto face=[&](V n,V u,V v){V q=p+n*k;quad(q-u-v,q+u-v,q+u+v,q-u+v,m);};
            face(a,b,c);face(b,c,a);face(c,a,b);
        }
    }
    void oval(V center,V scale,Finish m,int rings=16){
        patch(rings,8,m,[&](double u,double v){
            double t=u*tau,a=(v-.5)*tau/2;
            return center+V{scale.x*std::cos(a)*std::cos(t),scale.y*std::sin(a),scale.z*std::cos(a)*std::sin(t)};
        });
    }
    double belt(double x)const{return (high?1.048:.957)-.035*x-.061*sq(x/L)-.086*sq(sat((x-1.6)/.7));}
    double half(double x)const{
        double u=std::abs(x)/L;
        return W-.035*sq(u)-.072*sq(sat((u-.83)/.17))+.018*std::exp(-sq((std::abs(x)-axle)/.40));
    }
    double waist(double x,double y)const{
        double k=sat((y-sill)/(belt(x)-sill));
        return half(x)-.054*sq(1-k)+.021*std::sin(k*3.14)-.019*sq(sat((k-.94)/.06));
    }
    double crown(double x)const{
        if(high)return curve(x,{{-L,1.08},{-2.03,1.27},{-1.68,1.625},{-1.55,1.66},{-.45,1.69},{.39,1.661},{.56,1.6},{1.25,1.022},{1.9,.966},{L,.861}});
        return curve(x,{{-L,1.005},{-2.22,1.046},{-1.87,1.069},{-1.08,1.411},{-.87,1.454},{-.32,1.48},{.25,1.467},{.43,1.427},{1.19,.965},{1.75,.916},{2.1,.851},{L,.767}});
    }
    double shoulder(double x)const{return half(x)-.078-.119*sat((crown(x)-belt(x))/.48);}
    V side(double x,double y,double sign,double push=0)const{return {x,y,sign*(waist(x,y)+push)};}
    V upper(double x,double t,double sign,double push=0)const{
        double y=blend(belt(x),crown(x)-.064,t);
        double z=blend(waist(x,belt(x)),shoulder(x),t)+.047*std::sin(2.65*t)-.02235*t;
        return {x,y,sign*(z+push)};
    }
    V top(double x,double t,double lift=0)const{return {x,crown(x)-.031*sq(t)-.033*sq(sq(sq(t)))+lift,shoulder(x)*t};}
    double opening(double x)const{
        double d=std::abs(std::abs(x)-axle),r=radius+.052;
        if(d>r+.025)return sill;
        if(d>r)return blend(radius,sill,(d-r)/.025);
        return radius+std::sqrt(std::max(0.,r*r-d*d));
    }
    void flanks(int sign){
        std::vector<double> xs={-L,-L+.055,-L+.16,-1.89,-1.82,-1.65,-1.56,-1.46,-1.26,-1.17,-1.08,-.98,-.87,-.74,-.45,-.32,-.235,-.145,.25,.39,.43,.56,.81,.94,1.06,1.19,1.25,1.75,1.90,2.1,L};
        for(int j=1;j<(low?22:64);++j)xs.push_back(-L+2*L*j/(low?22:64));
        int arc=low?12:26;
        for(int e:{-1,1}){
            double r=radius+.052;
            xs.push_back(axle*e-r-.025);xs.push_back(axle*e+r+.025);
            for(int i=0;i<=arc;i++)xs.push_back(axle*e+r*std::cos(i*tau*.5/arc));
        }
        std::sort(xs.begin(),xs.end());
        for(size_t i=1;i<xs.size();++i){
            double a=xs[i-1],b=xs[i],mid=(a+b)*.5;
            if(b-a<.0000001)continue;
            double band=high?.834:.769;
            double layers[]={sill,sill+.06,.436,.565,band,band+.031,band+.156,2};
            for(int j=0;j<7;j++){
                auto surf=[&](double u,double v){
                    double x=blend(a,b,u);
                    auto level=[&](double h){return std::clamp(h,opening(x),belt(x));};
                    double y=blend(level(layers[j]),level(layers[j+1]),v);
                    return side(x,y,sign);
                };
                if(layers[j]>=belt(mid)||layers[j+1]<opening(mid)-.02)continue;
                Finish mat=police&&j>=4&&j<=5&&mid> -L+.14&&mid<L-.16?Cobalt:Enamel;
                if(j==0)mat=high?Black:Seam;
                patch(1,1,mat,surf);
            }
            if(opening(mid)>sill){
                patch(1,1,Black,[&](double u,double v){
                    double x=blend(a,b,u);return side(x,opening(x),sign,-v*.295);
                });
                patch(1,1,high?Black:Enamel,[&](double u,double v){
                    double x=blend(a,b,u);return side(x,opening(x)+v*(high?.044:.021),sign,.009);
                });
            }
            bool glazing=mid>(high?-1.65:-1.46)&&mid<1.06;
            bool pillar=(mid>-.235&&mid<-.145)||(mid>-1.26&&mid<-1.17&&high);
            double frame[]={0,.058,.094,.87,.913,1};
            for(int j=0;j<5;j++){
                Finish mat=!glazing||j==0||j==4?Enamel:(pillar||j!=2?Seam:Window);
                patch(1,j==2&&!low?4:1,mat,[&](double u,double v){
                    double x=blend(a,b,u),t=blend(frame[j],frame[j+1],v);
                    double end=sat((std::abs(x+.16)-.79)/.45);
                    return upper(x,t+end*end*.047*std::sin(tau*t),sign);
                });
            }
            if(glazing)patch(1,1,Chrome,[&](double u,double v){
                double x=blend(a,b,u),t=.065+.017*v;
                return upper(x,t+sq(sat((std::abs(x+.16)-.79)/.45))*.047*std::sin(tau*t),sign,.002);
            });
            part=mid<hinge?Lid:Shell;
            bool windshield=mid>=.43&&mid<(high?1.25:1.19);
            bool back=mid>(high?-2.1:-1.89)&&mid<hinge-.02;
            for(int j=0;j<3;j++){
                double edge[]={0,.92,.968,1};
                Finish m=(windshield||back)?(j==0?Window:j==1?Black:Enamel):Enamel;
                patch(1,j==0&&!low?8:1,m,[&](double u,double v){return top(blend(a,b,u),sign*blend(edge[j],edge[j+1],v));});
            }
            part=Shell;
        }
        if(low)return;
        for(double x:{-1.17,-.145,1.06}){
            patch(1,10,Seam,[&](double u,double v){
                double a=x+u*.008-.05*(1-v);
                return side(a,blend(opening(a)+.045,belt(a),v),sign,.003);
            });
        }
        for(double x:{-.91,.02}){
            double h=belt(x)-.115;
            oval(side(x,h,sign,.004),{.118,.031,.012},Seam);
            oval(side(x,h+.011,sign,.022),{.108,.019,.019},Chrome);
        }
        prism({.845,belt(.845)+.069,sign*(W+.009)},{.147,.056,.186},Black);
        oval({.798,belt(.845)+.116,sign*(W+.117)},{.106,.084,.144},Enamel);
        oval({.716,belt(.845)+.116,sign*(W+.117)},{.031,.066,.115},Window);
        prism({.875,belt(.845)+.109,sign*(W+.163)},{.044,.013,.124},sign<0?TurnL:TurnR);
        if(high)prism({-.48,1.69,sign*.616},{1.91,.039,.037},Chrome);
    }
    // Rounded bumper returns, light clusters, tailgate and front air intakes.
    V cap(int e,double t,double h,double push=0)const{
        double x=L*e;
        double bow=.077+.043*std::exp(-sq((h-.487)/.134));
        return {e*(L+bow*(1-t*t)+push),h,t*waist(x,h)};
    }
    void fascia(int e){
        auto panel=[&](double l,double r,double h,double t,Finish m,double d){
            patch(low?3:12,3,m,[&](double u,double v){double z=blend(l,r,u),y0=blend(h,t,v);
                if(d>0&&std::abs(l)>.49&&y0>.48)y0+=.115*(std::abs(z)-.70);
                return cap(e,z,y0,d);});
        };
        double y=belt(e*L);
        panel(-1,1,sill,.283,Black,0);panel(-1,1,.283,.585,Enamel,0);
        panel(-1,-.60,.585,y,Enamel,0);panel(.60,1,.585,y,Enamel,0);
        if(e<0)part=Lid;
        panel(-.60,.60,.585,y,Enamel,0);
        patch(16,3,Enamel,[&](double u,double v){double t=2*u-1;return cap(e,t,y)*(1-v)+top(e*L,t)*v;});
        if(e<0){
            panel(-.60,.60,.585,.597,Seam,.004);
            panel(-.39,.39,.618,.799,Seam,.006);
            panel(-.347,.347,.64,.768,police?Cobalt:Chrome,.009);
            panel(-.38,.38,.795,.809,Chrome,.01);
            oval(cap(-1,0,high?.85:.903,.012),{.016,.046,.046},Chrome,18);
            oval(cap(-1,0,high?.85:.903,.021),{.016,.036,.036},Black);
            if(!low&&police){
                // Geometric lettering on the raised deck, plus fictional fleet number.
                const char* text[5]={"01110 11111 01111","01010 10001 10000","01010 10001 10000","11111 10001 10000","10001 10001 01111"};
                for(int j=0;j<5;j++)for(int k=0;k<17;k++)if(text[j][k]=='1'){
                    patch(1,1,Cobalt,[&](double u,double v){if(high)return cap(-1,((k+v)/17-.5)*.51,.999-.018*(j+u),.031);
                    return top(-1.945-.051*(j+u),((k+v)/17-.5)*.79,.008);});
                }
                for(int k=0;k<5;k++){
                    double a=.263-k*.126;
                    panel(a-.069,a,.662,.742,WhiteType,.011);
                    panel(a-.048,a-.02,.674,.73,Cobalt,.013);
                }
            }
        }else{
            panel(-.505,.505,.487,.722,Chrome,.013);
            panel(-.487,.487,.498,.704,Black,.019);
            panel(-.75,.75,.30,.441,Black,.009);
            for(int k=-7;k<=7;k++)panel(k*.062-.004,k*.062+.004,.501,.693,Alloy,.024);
            panel(-.335,.335,.398,.531,police?Cobalt:Chrome,.028);
        }
        part=Shell;
        for(int k:{-1,1}){
            double h=e<0?.686:.536;
            panel(k*.51,k*.994,h,h+.214,Black,.009);
            panel(k*.551,k*.967,h+.01,h+.197,e<0?Tail:Window,.015);
            panel(k*.593,k*.932,h+.125,h+.166,e<0?Led:Head,.021);
            panel(k*.599,k*.943,h+.034,h+.058,e<0?Led:Head,.022);
            panel(k*.895,k*.94,h+.037,h+.162,e<0?Led:Head,.024);
            panel(k*.612,k*.864,h+.073,h+.108,k<0?TurnL:TurnR,.028);
            panel(k*.623,k*.878,.343,.383,e<0?Brake:Head,.018);
            for(int j=0;j<2;j++)patch(5,1,e<0?(j?Led:Tail):Head,[&](double u,double v){
                double x=e*(L-u*.22);return side(x,h+.015+(j?.123:0)+v*(j?.026:.165),k,.007+j*.003);
            });
        }
    }
    void tyre(){
        part=Rim;
        int n=low?16:48;
        auto ring=[&](double a,double b,double z,double w,Finish mat){
            patch(n,1,mat,[&](double u,double v){
                double t=tau*u,r=blend(a,b,v);
                return V{r*std::cos(t),r*std::sin(t),blend(z,w,v)};
            });
        };
        ring(radius,radius,-.082,.082,Tyre);
        for(double k:{-1.,1.}){
            patch(n,5,Tyre,[&](double u,double v){
                double r=radius-.026*(1-std::cos(v*tau*.25));
                return V{r*std::cos(u*tau),r*std::sin(u*tau),k*(.082+.028*std::sin(v*tau*.25))};
            });
            ring(radius-.026,.222,.11*k,.111*k,Tyre);
            ring(.222,.198,.111*k,.116*k,Chrome);
            ring(.198,0,.096*k,.096*k,Black);
        }
        ring(.178,.065,.099,.099,Alloy);
        ring(.075,0,.125,.125,Chrome);
        ring(.045,0,.126,.126,Black);
        for(int j=0;j<10;j++){
            auto spoke=[&](double a,double r,double z){double t=tau*j/10+a;return V{r*std::cos(t),r*std::sin(t),z};};
            quad(spoke(-.18,.06,.124),spoke(.18,.06,.124),spoke(.16,.211,.116),spoke(-.03,.211,.116),Alloy);
            quad(spoke(-.18,.06,.125),spoke(-.10,.06,.125),spoke(.035,.211,.117),spoke(-.03,.211,.117),Chrome);
            if(!low&&j%2==0)oval(spoke(.0,.055,.126),{.009,.009,.005},Black,6);
        }
        if(!low)for(double z:{-.062,-.029,.029,.062})ring(radius+.001,radius+.001,z-.004,z+.004,Black);
        part=Shell;
    }
    struct Blank {};
    explicit Body(Blank):high(false),police(false),low(false),L(8),W(1.275),axle(2.98),radius(.48),sill(.3),roof(3.26),hinge(0){}
    explicit Body(bool crossover=false,bool patrol=true,bool lod=false):
        high(crossover),police(patrol),low(lod),L(high?2.176:2.274),W(high?.925:.903),axle(high?1.35:1.344),
        radius(high?.357:.329),sill(high?.233:.185),roof(high?1.69:1.48),hinge(high?-1.56:-.87){
        for(int s:{-1,1}){flanks(s);fascia(s);}
        prism({0,sill,0},{2*L-.2,.052,1.26},Black);
        prism({-L+.40,.57,0},{.75,.035,1.29},Black);
        prism({-L+.76,.813,0},{.065,.47,1.31},Seam);
        if(police){
            part=Bar;
            for(int s:{-1,1}){
                prism({-.088,roof+.017,s*.423},{.20,.067,.102},Black);
                oval({-.088,roof+.096,s*.287},{.135,.059,.342},s<0?RedBar:BlueBar);
                prism({-.088,roof+.047,s*.287},{.242,.022,.584},Seam);
            }
            prism({-.088,roof+.10,0},{.241,.097,.18},Alloy);
            part=Shell;
            oval({-L+.37,.64,0},{.21,.055,.28},Cobalt);
        }
        tyre();
    }
};
}
