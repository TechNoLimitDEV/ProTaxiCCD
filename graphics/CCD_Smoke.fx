// Optional first-person effect, independent of the phone and the driver skeleton.
uniform bool ToggleCabin < source="key"; keycode=121; mode="press"; >;
uniform bool DrawBreath < source="key"; keycode=122; mode="down"; >;
uniform bool Overlay < source="overlay_open"; >;
uniform float Dt < source="frametime"; >;
uniform float2 Tip < ui_label="Resting position"; ui_type="slider"; ui_min=0.0; ui_max=1.0; > = float2(0.578,0.883);
uniform float Density < ui_label="Smoke density"; ui_type="slider"; ui_min=0.0; ui_max=1.4; > = 0.82;
uniform bool ShowProp < ui_label="Show cigarette"; > = true;

texture2D CabinFrame : COLOR;
texture2D CabinPrev { Width=1; Height=1; Format=RGBA32F; };
texture2D CabinNext { Width=1; Height=1; Format=RGBA32F; };
sampler2D SceneTex { Texture=CabinFrame; };
sampler2D PrevTex { Texture=CabinPrev; };
sampler2D NextTex { Texture=CabinNext; };
void CabinVS(uint id : SV_VertexID,out float4 pos : SV_Position,out float2 uv : TEXCOORD)
{
    uv=float2((id<<1)&2,id&2);
    pos=float4(uv*float2(2,-2)+float2(-1,1),0,1);
}
// State: elapsed time (zero = hidden), heat, previous input, time left for exhale.
float4 CabinStep(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target {
    float4 s=tex2Dfetch(PrevTex,int2(0,0));
    if (ToggleCabin && !Overlay) return s.x>0.0 ? float4(0,0,0,0) : float4(0.001,0,0,0);
    if (!(s.x>0.0)) return float4(0,0,0,0);
    float dt=clamp(Dt*0.001,0.0,0.1);
    bool held=DrawBreath && !Overlay;
    float cloud=(s.z>0.5 && !held && s.y>0.22 && !Overlay) ? 2.8 : max(0.0,s.w-dt);
    float heat=lerp(s.y,held?1.0:0.0,1.0-exp(-dt*(held?5.0:3.0)));
    return float4(s.x+dt,heat,held?1.0:0.0,cloud);
}
float4 CabinSave(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target {
    return tex2Dfetch(NextTex,int2(0,0));
}
float grain(float2 p){
    float3 h=frac(p.xyx*float3(0.1031,0.1137,0.1199));
    h+=dot(h,h.yzx+19.19);
    return frac((h.x+h.y)*h.z);
}
float mist(float2 p){
    float2 i=floor(p), f=frac(p);
    f=f*f*(3.0-2.0*f);
    return lerp(lerp(grain(i),grain(i+float2(1,0)),f.x),
                lerp(grain(i+float2(0,1)),grain(i+1.0),f.x),f.y);
}
float4 CabinDraw(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target {
    float4 src=tex2D(SceneTex,uv);
    float4 s=tex2Dfetch(NextTex,int2(0,0));
    if(s.x<=0.0 || Overlay) return src;
    float t=s.x, h=s.y;
    float2 p=(uv-Tip)*float2(float(BUFFER_WIDTH)/float(BUFFER_HEIGHT),1.0);
    p-=float2(0.005*sin(1.6*t)-0.055*h,0.004*cos(1.8*t)-0.028*h+0.19*(1.0-smoothstep(0.0,0.48,t)));
    if(abs(p.x)>0.57 || p.y < -0.80) return src;
    float3 c=src.rgb;
    float height=max(0.0,-p.y);
    if(p.y<0.0 && abs(p.x)<0.34 && height<0.51){
        float2 q=p*float2(29,15)+float2(0,t*1.45);
        float eddy=(mist(q*0.62)-0.5)+0.35*(mist(q*1.73)-0.5);
        float x=p.x+height*(0.136*sin(t*1.1-height*21)+0.28*eddy-0.12);
        float spread=0.0028+0.045*height;
        float a=x/spread, b=(x+height*0.128*sin(height*32-t*2))/spread;
        float thread=(exp(-a*a)+0.45*exp(-b*b))*smoothstep(0.0,0.016,height);
        thread*=(1.0-smoothstep(0.045,0.47,height))*(0.17+0.34*mist(q));
        c=lerp(c,float3(0.78,0.82,0.86),saturate(thread*Density));
    }
    if(ShowProp && length(p)<0.29){
        float2 axis=normalize(float2(-0.72+0.19*h,1.0));
        float u=dot(p,axis), v=dot(p,float2(axis.y,-axis.x));
        float r=0.009+0.016*saturate(u);
        float aa=1.2/float(BUFFER_HEIGHT);
        float body=1.0-smoothstep(r-aa,r+aa,abs(v));
        body*=smoothstep(-0.003,0.002,u)*(1.0-smoothstep(0.255,0.26,u));
        float n=grain(floor(float2(u,v)*970.0));
        float light=0.40+0.51*sqrt(saturate(1.0-v*v/(r*r)))-0.13*v/r;
        float3 paper=lerp(float3(0.87,0.84,0.78),float3(0.77,0.47,0.24),smoothstep(0.151,0.153,u));
        paper*=light*(0.95+0.08*n);
        float3 coal=lerp(float3(0.31,0.08,0.035),float3(1.0,0.43,0.055),saturate(n*0.65+h));
        float3 ash=(0.23+0.39*n)*light*float3(0.91,0.92,0.96);
        float3 stick=lerp(lerp(ash,coal,smoothstep(0.003,0.009,u+n*0.003)),paper,smoothstep(0.012,0.017,u+n*0.002));
        c=lerp(c,stick,body);
        c+=float3(1.0,0.29,0.046)*(0.085+0.4*h)*exp(-dot(p,p)*2300.0);
    }
    if(s.w>0.0){
        float age=1.0-s.w/2.8;
        float2 q=(p-float2(0.18*age-0.066,0.085-0.56*age))/(0.054+0.26*age);
        float noise=mist(q*2.3+t*0.24)+0.45*mist(q*5.1-t*0.32)+0.19*mist(q*12.5);
        float fog=smoothstep(0.0,0.17,age)*(1.0-smoothstep(0.19,1.0,age));
        fog*=exp(-dot(q,q)*1.65)*smoothstep(0.25,1.1,noise)*Density*0.48;
        c=lerp(c,float3(0.83,0.86,0.89),saturate(fog));
    }
    return float4(saturate(c),src.a);
}
technique CCD_Smoke < ui_label="Pro Taxi | Cabin (F10, hold F11)"; > {
    pass Update { VertexShader=CabinVS; PixelShader=CabinStep; RenderTarget=CabinNext; }
    pass StoreState { VertexShader=CabinVS; PixelShader=CabinSave; RenderTarget=CabinPrev; }
    pass Draw { VertexShader=CabinVS; PixelShader=CabinDraw; }
}
