#pragma once
#include "Service.h"
#include "Evolution.h"
#include "raylib.h"
#include "rlgl.h"
#include <vector>
#include <cmath>
using namespace dps;
constexpr Color whiteCar={210,218,230,255},navy={16,38,86,255},rubber={14,18,24,255},pane={23,39,57,255},redLamp={255,46,52,255},blueLamp={28,126,255,255},gold={255,210,137,255};
inline Vector3 vec(Point p,double h=0){return {(float)p.x,(float)h,(float)p.z};}
inline void box(float x,float y,float z,float a,float b,float c,Color color){DrawCube({x,y,z},a,b,c,color);}
inline void wheel(float x,float z){
    DrawCylinderEx({x,.35f,z-.12f},{x,.35f,z+.12f},.346f,.346f,24,rubber);
    DrawCylinderEx({x,.35f,z-.13f},{x,.35f,z+.13f},.222f,.222f,20,{116,126,142,255});
    DrawCylinderEx({x,.35f,z-.14f},{x,.35f,z+.14f},.098f,.098f,20,rubber);
}
inline void quad(Vector3 a,Vector3 b,Vector3 c,Vector3 d,Color tint){
    rlBegin(RL_TRIANGLES);rlColor4ub(tint.r,tint.g,tint.b,tint.a);
    for(auto p:{a,b,c,a,c,d})rlVertex3f(p.x,p.y,p.z);
    rlEnd();
}
inline void carModel(Point p,Point dir,Color paint,bool patrol,bool lit,bool open,double time,bool braking){
    rlPushMatrix();rlTranslatef(p.x,0,p.z);rlRotatef(-std::atan2(dir.z,dir.x)*RAD2DEG,0,1,0);
    box(0,.60f,0,4.6f,.51f,1.81f,paint);
    box(0,.345f,0,4.57f,.085f,1.76f,rubber);
    box(.02f,.92f,0,4.46f,.18f,1.79f,ColorBrightness(paint,.1f));
    box(-.13f,1.54f,0,1.86f,.07f,1.42f,paint);
    for(float k:{-1.f,1.f}){
        float w=.902f*k;
        quad({-1.83f,1,w},{-1.06f,1.51f,.7f*k},{.8f,1.51f,.7f*k},{1.53f,1,w},pane);
        quad({-.27f,1,w},{-.23f,1.52f,.705f*k},{-.15f,1.52f,.705f*k},{-.17f,1,w},rubber);
        quad({-1.88f,1,w},{-1.06f,1.56f,.71f*k},{-.86f,1.56f,.71f*k},{-1.55f,1,w},paint);
        quad({.72f,1.56f,.71f*k},{.81f,1.56f,.71f*k},{1.57f,1,w},{1.48f,1,w},paint);
        box(1.02f,1.09f,k, .25f,.125f,.23f,paint);
        box(-.1f,.88f,w,3.8f,.14f,.02f,patrol?navy:ColorBrightness(paint,-.14f));
        for(float x:{-.26f,-1.23f})box(x,.96f,.925f*k,.20f,.032f,.05f,whiteCar);
        wheel(1.46f,.861f*k);wheel(-1.47f,.861f*k);
        box(-2.31f,.81f,.632f*k,.06f,.19f,.46f,braking?RED:MAROON);
        box(-2.35f,.83f,.632f*k,.02f,.052f,.39f,redLamp);
        box(2.31f,.805f,.63f*k,.04f,.134f,.49f,RAYWHITE);
        box(-2.3f,.46f,.714f*k,.05f,.04f,.18f,RED);
        if(patrol){
            box(0,1.64f,.35f*k,.28f,.135f,.65f,(lit&&(int(time*7)%2==(k>0)))?(k>0?blueLamp:redLamp):(k>0?DARKBLUE:MAROON));
            box(0,1.565f,.35f*k,.26f,.062f,.05f,rubber);
        }
    }
    quad({-1.83f,1,-.9f},{-1.06f,1.516f,-.7f},{-1.06f,1.516f,.7f},{-1.83f,1,.9f},pane);
    quad({1.53f,1,-.9f},{.8f,1.516f,-.7f},{.8f,1.516f,.7f},{1.53f,1,.9f},pane);
    box(-2.33f,.71f,0,.03f,.195f,.59f,patrol?DARKBLUE:LIGHTGRAY);
    box(2.32f,.647f,0,.04f,.23f,.69f,rubber);
    if(open){box(-2.16f,1.36f,0,.1f,.88f,1.67f,paint);box(-2.27f,1.36f,0,.1f,.68f,1.48f,rubber);}
    rlPopMatrix();
}
struct District {
    std::vector<Vector3> pos;
    std::vector<Color> colors;
    Mesh mesh{};
    Material surface{};
    void tile(Vector3 a,Vector3 b,Vector3 c,Vector3 d,Color col){
        for(auto p:{a,b,c,a,c,d}){pos.push_back(p);colors.push_back(col);}
    }
    void wall(Point a,Point b,double low,double high,Color col){
        tile(vec(a,low),vec(b,low),vec(b,high),vec(a,high),col);
    }
    void street(Point a,Point b,double left,double right,double h,Color tint){
        auto r=(b-a).unit().right();
        tile(vec(a+r*left,h),vec(b+r*left,h),vec(b+r*right,h),vec(a+r*right,h),tint);
    }
    void create(const City& c){
        for(auto& b:c.blocks){
            if(b.edge.front().length()>950 || b.h<4)continue;
            int k=0;
            for(size_t i=1;i<b.edge.size();i++){
                auto a=b.edge[i-1],e=b.edge[i],v=(e-a).unit();
                double len=(e-a).length();
                if(len<.1)continue;
                Color facade=b.h>70?Color{26,48,69,255}:Color{45,46,57,255};
                if(b.id==547413255||b.id==547413254||b.id==547413253)facade={99,63,46,255};
                wall(a,e,0,b.h,ColorBrightness(facade,(float)(v.x*.07)));
                if(a.length()>640||len>250)continue;
                auto offset=v.right()*.10;
                for(double y=2;y+2<b.h;y+=b.h>70?4.1:3.35){
                    ++k;
                    wall(a+offset,e+offset,y,y+.12,{71,81,95,255});
                    for(double x=.45;x+2.35<len;x+=3.1){
                        unsigned hash=(unsigned)(x*41+y*77+b.id+k*323);
                        if(hash%13>3)continue;
                        auto p=a+offset+v*x;
                        wall(p,p+v*2.35,y+.3,y+1.94,(hash%3==0)?Color{237,193,119,255}:Color{101,139,170,255});
                    }
                }
            }
        }
        presnya::Tower t;
        Color finish[]={{37,84,119,255},{201,208,223,255},{21,46,69,255},{18,36,52,255},gold,GRAY,GRAY};
        auto world=[](presnya::Vec v){return vec({74.35+v.x*.717-v.y*.697,-193.3-v.x*.697-v.y*.717},v.z);};
        for(auto& f:t.mesh)tile(world(f.a),world(f.b),world(f.c),world(f.d),ColorBrightness(finish[f.surface],float(.052*std::sin(f.a.z*.044))));
        for(size_t i=1;i<c.axis.size();++i){
            auto d=(c.axis[i]-c.axis[i-1]).unit();
            auto a=c.axis[i-1]-d*1.1,b=c.axis[i]+d*1.1;
            street(a,b,-12,12,0,{44,48,55,255});
            for(int sign:{-1,1}){
                street(a,b,12*sign,25*sign,.025,{76,80,89,255});
                street(a,b,11.55*sign,11.7*sign,.04,LIGHTGRAY);
                street(a,b,.12*sign,.24*sign,.04,LIGHTGRAY);
                street(a,b,12*sign,12.25*sign,.15,GRAY);
            }
        }
        for(double s=0;s<c.length-3;s+=7)for(int n:{-2,-1,1,2})street(c.at(s),c.at(s+3),3.7*n,3.7*n+.105,.038,{170,172,169,255});
        mesh.vertexCount=(int)pos.size();mesh.triangleCount=mesh.vertexCount/3;
        mesh.vertices=(float*)MemAlloc(pos.size()*sizeof(Vector3));
        mesh.colors=(unsigned char*)MemAlloc(colors.size()*sizeof(Color));
        std::copy(pos.begin(),pos.end(),reinterpret_cast<Vector3*>(mesh.vertices));
        std::copy(colors.begin(),colors.end(),reinterpret_cast<Color*>(mesh.colors));
        UploadMesh(&mesh,false);surface=LoadMaterialDefault();pos.clear();colors.clear();
    }
    void draw(){
        Matrix id{};id.m0=id.m5=id.m10=id.m15=1;
        DrawMesh(mesh,surface,id);
    }
};
