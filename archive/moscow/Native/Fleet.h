#pragma once
#include "ElectricBus.h"
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "Service.h"

namespace traffic {
using namespace dps::coach;
struct Geometry {
    Mesh parts[Parts]{};
    float axle=0,track=0,r=0,hx=0,hy=0;
    void upload(const Body& body,bool bus=false){
        axle=float(body.axle);track=float(bus?1.235:body.W-.107);r=float(body.radius);
        hx=float(body.hinge);hy=float(body.roof-.025);
        for(int i=0;i<Parts;i++){
            const auto& src=body.piece[i];if(src.empty())continue;
            auto& m=parts[i];m.vertexCount=int(src.size());m.triangleCount=m.vertexCount/3;
            m.vertices=(float*)MemAlloc(12*m.vertexCount);
            m.normals=(float*)MemAlloc(12*m.vertexCount);
            m.texcoords=(float*)MemAlloc(8*m.vertexCount);
            for(int j=0;j<m.vertexCount;j++){
                auto& v=src[j];
                auto write=[](float* to,V a){to[0]=float(a.x);to[1]=float(a.y);to[2]=float(a.z);};
                write(m.vertices+3*j,v.p);write(m.normals+3*j,v.n);
                m.texcoords[2*j]=float(v.mat);m.texcoords[2*j+1]=0;
            }
            UploadMesh(&m,false);
        }
    }
    void close(){for(auto& part:parts)if(part.vertexCount)UnloadMesh(part);}
};
struct Fleet {
    Geometry police[2],civil[2][2],bus;
    Material material{};
    int color=-1,state=-1,blink=-1,view=-1,day=-1;
    void init(){
        for(int i=0;i<2;i++){
            police[i].upload(Body(i,true));
            for(int k=0;k<2;k++)civil[i][k].upload(Body(i,false,k));
        }
        bus.upload(ElectricBus(),true);
        material=LoadMaterialDefault();
        material.shader=LoadShaderFromMemory(R"(#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec2 vertexTexCoord;
uniform mat4 mvp;
uniform mat4 matModel;
out vec3 pos;
out vec3 norm;
flat out int surface;
void main(){
    gl_Position=mvp*vec4(vertexPosition,1.);
    pos=(matModel*vec4(vertexPosition,1.)).xyz;
    norm=normalize(mat3(matModel)*vertexNormal);
    surface=int(vertexTexCoord.x+.5);
})",R"(#version 330
in vec3 pos;
in vec3 norm;
flat in int surface;
out vec4 fragColor;
uniform vec3 paint;
uniform vec4 modes;
uniform vec2 indicators;
uniform vec3 eye;
uniform float daylight;
const vec3 swatch[21]=vec3[](
    vec3(.87),vec3(.039,.066,.094),vec3(.034,.185,.446),vec3(.026,.036,.047),
    vec3(.63,.68,.77),vec3(.078,.082,.084),vec3(.26,.305,.36),
    vec3(.46,.005,.009),vec3(.58,.018,.018),vec3(.86,.06,.076),vec3(.6,.73,.85),
    vec3(.24,.041,.018),vec3(.24,.041,.018),vec3(.68,.012,.02),vec3(.025,.19,.57),
    vec3(.9),vec3(.035,.045,.054),vec3(.96,.57,.11),vec3(.06,.62,.89),vec3(.035,.36,.61),vec3(1.,.66,.08));
void main(){
    vec3 V=normalize(eye-pos),N=normalize(norm);
    if(dot(V,N)<0.)N=-N;
    vec3 R=reflect(-V,N);
    float fres=pow(1.-clamp(dot(N,V),0.,1.),4.);
    vec3 base=surface==0?paint:swatch[surface];
    float diffuse=max(0.,dot(N,normalize(vec3(.25,.87,-.57))));
    float shine=(surface==1||surface==4)?.62:surface==5?.018:surface==0?.24:.13;
    vec3 col=base*(.32+.22*daylight+.27*max(N.y,0.)+.34*diffuse);
    float horizon=smoothstep(-.25,.25,R.y);
    vec3 env=mix(vec3(.025,.035,.056),vec3(.18,.25,.35)+daylight*.32,horizon);
    float strip=exp(-abs(R.y-.27)*17.)*.46+exp(-abs(R.y-.63)*26.)*.28;
    float ang=atan(R.x,R.z);
    float grid=smoothstep(.86,.96,sin(ang*32.))*smoothstep(.2,.8,sin(33.*R.y))*(1.-smoothstep(.28,.51,abs(R.y)));
    env+=vec3(.9,.83,.66)*(strip+grid*.44);
    col+=env*shine*(.5+fres);
    col+=vec3(.95,.91,.85)*pow(max(0.,dot(R,normalize(vec3(.24,.88,-.43)))),64.)*shine*2.;
    col*=.59+.41*smoothstep(.05,.70,pos.y);
    if(surface==7||surface==8)col+=vec3(.32,.008,.012)*(.18+modes.y);
    if(surface==9)col+=vec3(1.,.08,.055)*(.83+modes.y)+vec3(.18)*modes.y;
    if(surface==10)col+=vec3(.47,.52,.62)*modes.w;
    if(surface==11||surface==12)col+=vec3(1.,.45,.02)*indicators[surface-11];
    if(surface==13)col+=vec3(1.7,.32,.28)*max(0.,-modes.x);
    if(surface==14)col+=vec3(.24,.56,1.9)*max(0.,modes.x);
    if(surface==20||surface==17)col+=base*.66;
    if(surface==1)col*=.73;
    if(modes.z>0.)col+=max(vec3(0.),modes.x*vec3(-.2,.015,.25))*fres;
    fragColor=vec4(mix(col,vec3(.19,.25,.33)+daylight*.17,1.-exp(-.0025*length(pos-eye))),1.);
})");
        auto sh=material.shader;
        color=GetShaderLocation(sh,"paint");state=GetShaderLocation(sh,"modes");blink=GetShaderLocation(sh,"indicators");
        view=GetShaderLocation(sh,"eye");day=GetShaderLocation(sh,"daylight");
        sh.locs[SHADER_LOC_MATRIX_MODEL]=GetShaderLocation(sh,"matModel");
    }
    void begin(Camera3D camera,float sun){
        SetShaderValue(material.shader,view,&camera.position,SHADER_UNIFORM_VEC3);
        SetShaderValue(material.shader,day,&sun,SHADER_UNIFORM_FLOAT);
    }
    void draw(Geometry& model,dps::Point p,dps::Point dir,Color paint,float spin,float steer,float tailgate,float flash,bool brake,bool left,bool right,bool lights){
        Vector3 colorVec{paint.r/255.f,paint.g/255.f,paint.b/255.f};
        Vector4 values{flash,brake?1.f:0.f,flash!=0?1.f:0.f,lights?1.f:0.f};
        Vector2 signals{left?1.f:0.f,right?1.f:0.f};
        SetShaderValue(material.shader,color,&colorVec,SHADER_UNIFORM_VEC3);
        SetShaderValue(material.shader,state,&values,SHADER_UNIFORM_VEC4);
        SetShaderValue(material.shader,blink,&signals,SHADER_UNIFORM_VEC2);
        Matrix base=MatrixMultiply(MatrixRotateY(float(-std::atan2(dir.z,dir.x))),MatrixTranslate(float(p.x),0,float(p.z)));
        DrawMesh(model.parts[Shell],material,base);
        if(model.parts[Bar].vertexCount)DrawMesh(model.parts[Bar],material,base);
        if(model.parts[Lid].vertexCount){
            Matrix t=MatrixMultiply(MatrixTranslate(-model.hx,-model.hy,0),MatrixRotateZ(-tailgate*1.14f));
            t=MatrixMultiply(t,MatrixTranslate(model.hx,model.hy,0));
            DrawMesh(model.parts[Lid],material,MatrixMultiply(t,base));
        }
        for(int end:{-1,1})for(int sign:{-1,1}){
            Matrix w=MatrixMultiply(MatrixScale(1,1,float(sign)),MatrixRotateZ(-spin/model.r));
            if(end>0)w=MatrixMultiply(w,MatrixRotateY(-steer));
            w=MatrixMultiply(w,MatrixTranslate(end*model.axle,model.r,sign*model.track));
            DrawMesh(model.parts[Rim],material,MatrixMultiply(w,base));
        }
    }
    void close(){
        for(auto& car:police)car.close();
        for(auto& level:civil)for(auto& car:level)car.close();
        bus.close();UnloadMaterial(material);
    }
};
}
