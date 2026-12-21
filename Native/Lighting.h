#pragma once
#include "Scene.h"
struct Lighting {
    Shader shader{};
    void init(District& city){
        shader=LoadShaderFromMemory(R"(#version 330
in vec3 vertexPosition;
in vec4 vertexColor;
uniform mat4 mvp;
out vec3 world;
out vec4 paint;
void main(){
    gl_Position=mvp*vec4(vertexPosition,1.);
    world=vertexPosition;
    paint=vertexColor;
})",R"(#version 330
in vec3 world;
in vec4 paint;
uniform vec3 cameraPos;
uniform vec4 patrol;
uniform vec3 weather;
uniform vec2 lamps[10];
out vec4 frag;
float hash(vec2 v){return fract(sin(dot(mod(v,8192.),vec2(12.9898,78.233)))*43758.5453);}
void main(){
    vec3 n=normalize(cross(dFdx(world),dFdy(world)));
    vec3 eye=cameraPos-world;
    float dst=length(eye);
    vec3 view=normalize(eye);
    vec2 p=world.xz;
    vec2 f=patrol.zw;
    vec2 q=p-patrol.xy;
    vec2 local=vec2(dot(f,q),dot(vec2(-f.y,f.x),q));
    float wet=weather.x;
    float grain=hash(floor(p*32.))-.5;
    float street=float(world.y>=-.02 && world.y<.2);
    vec3 c=paint.rgb;
    float ambient=.57+.32*max(0.,dot(n,normalize(vec3(-.2,.9,.42))));
    vec3 rgb=c*ambient;
    vec3 reflection=reflect(-view,n);
    float fresnel=pow(1.-abs(dot(n,view)),3.);
    if(world.y>3. && dst>23.){
        float windowLight=step(.73,c.r)+step(.48,c.g)*step(c.r,.55);
        rgb+=c*windowLight*.45;
        rgb+=vec3(.07,.1,.15)*(.5+.5*reflection.y)*fresnel;
    }
    if(dst<160.){
        vec3 light=vec3(0.);
        float glare=0.;
        for(int i=0;i<10;i++){
            vec3 delta=vec3(lamps[i].x-p.x,9.-world.y,lamps[i].y-p.y);
            float strength=1./(1.+.014*dot(delta,delta));
            float spec=pow(max(0.,dot(reflection,normalize(delta))),46.);
            glare+=strength*spec;
            light+=vec3(1.,.88,.75)*strength*max(0.,dot(n,normalize(delta)))*.85;
        }
        rgb+=c*light;
        float x=local.x;
        float w=abs(local.y);
        float beam=(1.-smoothstep(.2,1.3+w*.07,abs(w-.66)/max(1.,x*.22)))*smoothstep(2.,4.,x)*(1.-smoothstep(6.,25.,x));
        vec3 flash=weather.y>0.?vec3(.045,.22,1.):vec3(1.,.024,.028);
        float falloff=abs(weather.y)/(1.+dot(q,q)*.24);
        rgb+=flash*falloff*(.28+max(0.,dot(n,normalize(vec3(-q.x,1.8-world.y,-q.y))))*.7);
        if(street>.5){
            float rough=grain*.14+.93+.04*sin(p.x*23.+p.y*12.);
            rgb*=rough*(1.-.24*wet);
            rgb+=vec3(.58,.68,.82)*weather.z*beam*(rough-.66);
            rgb+=vec3(1.,.88,.73)*glare*(.14+wet*rough);
            rgb+=vec3(.55,.008,.003)*(1.-smoothstep(0.,.26+.2*abs(x+2.),abs(w-.64)))*smoothstep(-6.,-2.,x)*(1.-smoothstep(-2.,-1.,x))*(wet+.22)*rough;
            float shadow=1.-smoothstep(.92,1.35,length(vec2(max(0.,abs(x)-1.4),w)));
            rgb*=1.-shadow*.83;
        }
        if(world.y>.3 && abs(x)<2.5 && w<1.2){
            rgb+=vec3(.16,.23,.33)*fresnel;
            if(c.r>.82 && c.g<.35)rgb+=vec3(.34,.03,.02);
            if(world.y>1.55 && world.y<1.75)rgb+=flash*abs(weather.y)*.65;
        }
    }
    float haze=1.-exp(-dst*.0024);
    rgb=mix(rgb,vec3(.18,.235,.32),haze);
    frag=vec4(rgb,paint.a);
})");
        city.surface.shader=shader;
    }
    void begin(const Service& s,Camera3D cam){
        Vector4 car{float(s.car.x),float(s.car.z),float(s.forward().x),float(s.forward().z)};
        Vector3 weather{s.rain?1.f:0.f,s.beacon?(int(s.clock*7)%2?1.f:-1.f):0.f,s.headlights?1.f:0.f};
        Vector2 lamps[10];
        double start=std::round((s.map.nearest(s.actor())-9)/31);
        for(int i=0;i<10;++i){
            auto p=s.map.at(9+31*(start+i/2-2),i%2?9:-9);
            lamps[i]={float(p.x),float(p.z)};
        }
        SetShaderValue(shader,GetShaderLocation(shader,"cameraPos"),&cam.position,SHADER_UNIFORM_VEC3);
        SetShaderValue(shader,GetShaderLocation(shader,"patrol"),&car,SHADER_UNIFORM_VEC4);
        SetShaderValue(shader,GetShaderLocation(shader,"weather"),&weather,SHADER_UNIFORM_VEC3);
        SetShaderValueV(shader,GetShaderLocation(shader,"lamps[0]"),lamps,SHADER_UNIFORM_VEC2,10);
        BeginShaderMode(shader);
    }
};
