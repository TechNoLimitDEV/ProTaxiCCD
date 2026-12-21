// First-person cup. Hold F9 to bring the cup up; release to lower it.
uniform bool SipKey < source="key"; keycode=120; mode="down"; >;
uniform bool InMenu < source="overlay_open"; >;
uniform float FrameMs < source="frametime"; >;
uniform float CupScale < ui_label="Cup size"; ui_type="slider"; ui_min=0.55; ui_max=1.35; > = 1.0;
texture2D CoffeeFrame : COLOR;
texture2D CoffeePrev { Width=1; Height=1; Format=RGBA32F; };
texture2D CoffeeNext { Width=1; Height=1; Format=RGBA32F; };
sampler2D FrameCoffee { Texture=CoffeeFrame; };
sampler2D LastSip { Texture=CoffeePrev; };
sampler2D ThisSip { Texture=CoffeeNext; };
void CoffeeVS(uint id : SV_VertexID,out float4 pos : SV_Position,out float2 uv : TEXCOORD) {
    uv=float2((id<<1)&2,id&2);
    pos=float4(uv*float2(2,-2)+float2(-1,1),0,1);
}
float4 Pour(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target {
    float4 s=tex2Dfetch(LastSip,int2(0,0));
    float dt=clamp(FrameMs*0.001,0.0,0.1);
    if(InMenu) return float4(0,0,0,0);
    float rise=saturate(s.x+(SipKey?1.32:-1.55)*dt);
    return float4(rise,rise>0.0?s.y+dt:0.0,0,0);
}
float4 SaveCoffee(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target {
    return tex2Dfetch(ThisSip,int2(0,0));
}
float4 ShowCoffee(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target {
    float4 src=tex2D(FrameCoffee,uv);
    float2 s=tex2Dfetch(ThisSip,int2(0,0)).xy;
    if(s.x<=0.0) return src;
    float k=smoothstep(0.0,1.0,s.x);
    float tilt=smoothstep(0.56,1.0,k);
    float2 p=uv-float2(0.73-0.212*k,1.22-0.45*k+0.006*sin(s.y*4));
    p.x*=float(BUFFER_WIDTH)/float(BUFFER_HEIGHT);
    float r=CupScale*(0.078+0.072*k);
    float a=0.22*(1.0-k)+0.038*sin(2.6*s.y);
    p=float2(dot(p,float2(cos(a),sin(a))),dot(p,float2(-sin(a),cos(a))))/r;
    if(abs(p.x)>1.12 || p.y < -1.15 || p.y>3.25) return src;
    float aa=1.25/(BUFFER_HEIGHT*r);
    float depth=0.27+0.45*tilt;
    float width=0.97-0.071*p.y;
    float u=p.x/max(width,0.1);
    float z=sqrt(saturate(1.0-u*u));
    float v=p.y-z*depth;
    float diffuse=0.45+0.45*z-0.18*u;
    float3 paper=float3(0.95,0.90,0.81);
    float3 gold=float3(1.0,0.76,0.052);
    float3 dark=float3(0.12,0.13,0.15);
    float2 grid=float2(asin(clamp(u,-1.0,1.0))*4.0,(v-0.74)*4.0);
    float checker=2.0*frac(0.5*(floor(grid.x)+floor(grid.y)));
    if(v>0.74 && v<1.24) gold=lerp(gold,dark,checker);
    float3 body=(v>0.52 && v<2.35 ? gold : paper)*diffuse;
    body*=0.61+0.39*smoothstep(0.14,0.36,v);
    float mask=(1.0-smoothstep(width-aa,width+aa,abs(p.x)))*step(0.0,p.y)*(1.0-smoothstep(2.80,2.83,v));
    float3 col=lerp(src.rgb,body,mask);
    float d=length(float2(p.x,p.y/depth));
    float skirt=length(float2(p.x,max(p.y-0.165,0.0)/depth));
    float lid=1.0-smoothstep(1.02-aa,1.02+aa,min(d,p.y>0.0?skirt:2.0));
    float3 cover=dark*(0.51+0.62*z-0.32*p.x);
    if(d<1.02) {
        float highlight=exp(-abs(d-0.94)*74.0)+0.6*exp(-abs(d-0.78)*84.0);
        cover=dark*(1.0-0.30*p.x+0.19*p.y)+highlight*float3(0.31,0.31,0.32);
        cover+=0.12*exp(-abs(d-0.86)*19.0)*saturate(-p.x+0.12);
        float hole=length(float2(p.x/0.205,(p.y/depth-0.675)/0.065));
        cover*=0.17+0.83*smoothstep(0.84,1.08,hole);
        cover*=0.7+0.30*smoothstep(0.016,0.034,length(p+float2(0,depth*0.56)));
    }
    col=lerp(col,cover,lid);
    return float4(saturate(col),src.a);
}
technique CCD_Coffee < ui_label="Pro Taxi | Coffee (hold F9)"; > {
    pass Raise { VertexShader=CoffeeVS; PixelShader=Pour; RenderTarget=CoffeeNext; }
    pass Remember { VertexShader=CoffeeVS; PixelShader=SaveCoffee; RenderTarget=CoffeePrev; }
    pass Drink { VertexShader=CoffeeVS; PixelShader=ShowCoffee; }
}
