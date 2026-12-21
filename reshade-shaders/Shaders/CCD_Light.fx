// Pro Taxi City Car Driving / 0.1
// SDR post-process. Put above CCD_Taxi. No depth access required.
uniform float Detail < ui_label="Texture detail"; ui_type="slider"; ui_min=0.0; ui_max=0.6; > = 0.19;
uniform float Smooth < ui_label="Edge smoothing"; ui_type="slider"; ui_min=0.0; ui_max=1.0; > = 0.62;
uniform float Glow < ui_label="Highlight diffusion"; ui_type="slider"; ui_min=0.0; ui_max=0.5; > = 0.12;
uniform float Exposure < ui_label="Exposure (EV)"; ui_type="slider"; ui_min=-1.0; ui_max=1.0; > = 0.04;
uniform float Warmth < ui_label="Temperature"; ui_type="slider"; ui_min=-1.0; ui_max=1.0; > = 0.18;
uniform float ColorAmount < ui_label="Saturation"; ui_type="slider"; ui_min=0.0; ui_max=1.5; > = 0.97;
uniform float MixAmount < ui_label="Overall strength"; ui_type="slider"; ui_min=0.0; ui_max=1.0; > = 0.84;
uniform bool Split < ui_label="Compare (original left)"; > = false;
texture2D CCDLightFrame : COLOR;
sampler2D InputLight { Texture=CCDLightFrame; AddressU=CLAMP; AddressV=CLAMP; };
texture2D CCDBright { Width=BUFFER_WIDTH/4; Height=BUFFER_HEIGHT/4; Format=RGBA16F; };
texture2D CCDBlur { Width=BUFFER_WIDTH/4; Height=BUFFER_HEIGHT/4; Format=RGBA16F; };
sampler2D Bright { Texture=CCDBright; AddressU=CLAMP; AddressV=CLAMP; };
sampler2D Diffused { Texture=CCDBlur; AddressU=CLAMP; AddressV=CLAMP; };
static const float2 texelSize=float2(1.0/BUFFER_WIDTH,1.0/BUFFER_HEIGHT);
void LightVS(uint id : SV_VertexID,out float4 pos : SV_Position,out float2 uv : TEXCOORD)
{
    uv=float2((id<<1)&2,id&2);
    pos=float4(uv*float2(2,-2)+float2(-1,1),0,1);
}
float luma(float3 c){return dot(c,float3(0.2126,0.7152,0.0722));}
float3 brightPart(float2 uv){
    float3 c=tex2D(InputLight,uv).rgb;
    return c*c*smoothstep(0.69,1.0,luma(c));
}
float4 Extract(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target {
    float2 d=texelSize;
    return float4(0.25*(brightPart(uv+d)+brightPart(uv-d)+brightPart(uv+float2(d.x,-d.y))+brightPart(uv+float2(-d.x,d.y))),1);
}
float3 blurAxis(sampler2D sourceTex,float2 uv,float2 stepUV){
    float3 c=tex2D(sourceTex,uv).rgb*0.227027;
    c+=0.316216*(tex2D(sourceTex,uv-1.384615*stepUV).rgb+tex2D(sourceTex,uv+1.384615*stepUV).rgb);
    c+=0.070270*(tex2D(sourceTex,uv-3.230769*stepUV).rgb+tex2D(sourceTex,uv+3.230769*stepUV).rgb);
    return c;
}
float4 BlurX(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target {
    return float4(blurAxis(Bright,uv,float2(4*texelSize.x,0)),1);
}
float4 FinishLight(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target {
    float4 original=tex2D(InputLight,uv);
    float2 x=float2(texelSize.x,0), y=float2(0,texelSize.y);
    float3 n=tex2D(InputLight,uv-y).rgb, s=tex2D(InputLight,uv+y).rgb;
    float3 w=tex2D(InputLight,uv-x).rgb, e=tex2D(InputLight,uv+x).rgb;
    float3 low=min(min(n,s),min(w,e)),high=max(max(n,s),max(w,e));
    float edge=smoothstep(0.09,0.36,luma(high-low));
    float2 tangent=float2(luma(n-s),luma(e-w));
    float2 delta=texelSize*0.74*tangent/max(length(tangent),0.0001);
    float3 filtered=0.5*(tex2D(InputLight,uv+delta).rgb+tex2D(InputLight,uv-delta).rgb);
    float3 detail=clamp(original.rgb-(n+s+w+e)*0.25,-0.085,0.085);
    float3 c=lerp(original.rgb,filtered,Smooth*edge)+Detail*(1.0-edge)*detail;
    float3 linearColor=c*c*exp2(Exposure);
    linearColor*=1.0+Warmth*float3(0.09,0.01,-0.11);
    linearColor+=Glow*blurAxis(Diffused,uv,y*4.0);
    // Soft shoulder above middle gray, restrained shadow contrast.
    float3 hi=max(linearColor-0.60,0.0);
    linearColor=min(linearColor,0.60)+hi/(1.0+0.69*hi);
    c=sqrt(max(linearColor,0.0));
    c=lerp(luma(c).xxx,c,ColorAmount);
    c+=0.038*(c-0.5)*(1.0-abs(2.0*c-1.0));
    if(Split && uv.x<0.5) return original;
    return float4(lerp(original.rgb,saturate(c),MixAmount),original.a);
}
technique CCD_Light < ui_label="Pro Taxi | Light (SDR)"; >
{
    pass Highlights { VertexShader=LightVS; PixelShader=Extract; RenderTarget=CCDBright; }
    pass Horizontal { VertexShader=LightVS; PixelShader=BlurX; RenderTarget=CCDBlur; }
    pass Grade { VertexShader=LightVS; PixelShader=FinishLight; }
}
