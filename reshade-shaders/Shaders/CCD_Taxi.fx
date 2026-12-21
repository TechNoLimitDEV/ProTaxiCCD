// Pro Taxi City Car Driving / 0.1. ReShade FX, SDR. No add-on DLL or external services.
// State is private to this effect. Prices are virtual, independent of CCD.
uniform bool PhoneKey < source="key"; keycode=117; mode="press"; >;
uniform bool NextKey < source="key"; keycode=118; mode="press"; >;
uniform bool ActionKey < source="key"; keycode=119; mode="press"; >;
uniform bool BackKey < source="key"; keycode=120; mode="press"; >;
uniform bool MenuOpen < source="overlay_open"; >;
uniform float DeltaMs < source="frametime"; >;
uniform bool Click < source="mousebutton"; keycode=0; mode="press"; >;
uniform float2 MousePos < source="mousepoint"; >;
uniform bool MouseControl < ui_label="Mouse control (also clicks in game)"; > = false;
uniform float PhoneHeight < ui_label="Phone height"; ui_type="slider"; ui_min=0.36; ui_max=0.97; > = 0.73;
uniform float2 PhonePosition < ui_label="Phone position"; ui_type="slider"; ui_min=0.0; ui_max=1.0; > = float2(0.975,0.12);
uniform bool UseGPS < ui_label="Mirror CCD navigator"; > = false;
uniform float2 GPSTopLeft < ui_label="GPS top left"; ui_type="slider"; ui_min=0.0; ui_max=1.0; > = float2(0.01,0.71);
uniform float2 GPSSize < ui_label="GPS size"; ui_type="slider"; ui_min=0.01; ui_max=1.0; > = float2(0.24,0.26);
uniform bool Calibrate < ui_label="Show GPS frame and trigger crosshair"; > = false;
uniform bool PickupAssist < ui_label="Ruber: detect passenger HUD (experimental)"; > = false;
uniform float2 MarkerPos < ui_label="HUD point"; ui_type="slider"; ui_min=0.0; ui_max=1.0; > = float2(0.5,0.1);
uniform float3 MarkerRGB < ui_label="HUD color"; ui_type="color"; > = float3(0.1,0.82,0.21);
uniform float Tolerance < ui_label="HUD color tolerance"; ui_type="slider"; ui_min=0.01; ui_max=0.25; > = 0.08;

texture2D CCDFrame : COLOR;
sampler2D GameFrame { Texture=CCDFrame; };
texture2D CCDSheet < source="CCD_Shift.png"; > { Width=2048; Height=2048; Format=RGBA8; };
sampler2D Sheet { Texture=CCDSheet; };
texture2D CCDStore { Width=4; Height=1; Format=RGBA32F; };
texture2D CCDWork { Width=4; Height=1; Format=RGBA32F; };
sampler2D Store { Texture=CCDStore; };
sampler2D Work { Texture=CCDWork; };

void TaxiVS(uint id : SV_VertexID,out float4 pos : SV_Position,out float2 uv : TEXCOORD)
{
    uv=float2((id<<1)&2,id&2);
    pos=float4(uv*float2(2,-2)+float2(-1,1),0,1);
}
float2 phoneXY(float2 pixel)
{
    float2 screen=float2(BUFFER_WIDTH,BUFFER_HEIGHT);
    float scalePhone=min(screen.x/370.0,screen.y*PhoneHeight/640.0);
    return (pixel-(screen-float2(360,640)*scalePhone)*PhonePosition)/scalePhone;
}
float fareFor(int job, float secs)
{
    if(job==0) return 190.0+floor(secs*0.4);
    if(job==1) return 340.0;
    if(job==2) return 485.0;
    if(job==3) return 390.0;
    if(job==4) return 620.0;
    if(job==5) return 530.0;
    return 370.0;
}
int offer(int row,int batch) { return row==0?0:row+2*(batch%3); }

// 0 offline, 1 offers, 2 pickup, 3 waiting, 4 driving, 5 paid, 6 cancel, 7 summary.
float4 StepTaxi(float4 pos:SV_Position) : SV_Target
{
    float4 a=tex2Dfetch(Store,int2(0,0)); // phase, selected row, batch, phone visible
    float4 b=tex2Dfetch(Store,int2(1,0)); // income, rides, score in tenths, cancelled
    float4 d=tex2Dfetch(Store,int2(2,0)); // stage seconds, job, map, phase before cancel
    float4 e=tex2Dfetch(Store,int2(3,0)); // signature, HUD match seconds, armed, reserved
    if(e.x!=7319.0) {
        a=float4(0,0,0,1); b=float4(0,0,50,0); d=0.0; e=float4(7319,0,0,0);
    }
    float dt=(MenuOpen || Calibrate) ? 0.0 : clamp(DeltaMs*0.001,0.0,0.2);
    int phase=int(a.x);
    if(phase>=2 && phase<=4) d.x=min(5999.0,d.x+dt);
    if(phase==1){
        d.x+=dt;
        if(d.x>=45.0 && !ActionKey && !Click){d.x=0; a.z=(int(a.z)+1)%3;}
    }
    bool autoBoard=false;
    if(PickupAssist && d.y==0 && (phase==2||phase==3) && !MenuOpen && !Calibrate) {
        float3 rgb=tex2Dlod(GameFrame,float4(MarkerPos,0,0)).rgb;
        if(distance(rgb,MarkerRGB)<Tolerance) e.y+=dt;
        else { e.y=0; e.z=1; }
        autoBoard=e.z>0 && e.y>=0.85;
    }
    if(!MenuOpen && !Calibrate && PhoneKey) a.w=1.0-a.w;
    if(!MenuOpen && !Calibrate && a.w>0 && !PhoneKey) {
        float2 p=phoneXY(MousePos);
        bool tap=Click && MouseControl && p.x>=21 && p.x<339;
        bool go=ActionKey || (tap && p.y>=541 && p.y<=591);
        bool back=BackKey || (tap && p.y>591 && p.y<620);
        bool cycle=NextKey || (tap && p.y>=135 && p.y<175);
        if(phase==0 && go) a.x=1;
        else if(phase==1) {
            if(cycle) {a.y=(int(a.y)+1)%3; d.x=0;}
            if(tap && p.y>=176 && p.y<536) {a.y=floor((p.y-176)/120.0); d.x=0;}
            if(back) a.x=7;
            else if(go) {
                a.x=2; d=float4(0,offer(int(a.y),int(a.z)),UseGPS?1:0,0); e.yz=0.0;
            }
        }
        else if(phase>=2 && phase<=4) {
            if(cycle) d.z=1.0-d.z;
            if(back) {d.w=a.x; a.x=6;}
            else if(go && phase<4) {a.x+=1; d.x=0;}
            else if(go && phase==4) {
                b.x+=fareFor(int(d.y),d.x); b.y+=1; b.z=min(50.0,b.z+1); a.x=5;
            }
        }
        else if(phase==5 && (go||back)) {
            a.x=back?7:1; a.z=(int(a.z)+1)%3; d.x=0;
        }
        else if(phase==6) {
            if(back) a.x=d.w;
            else if(go) { b.w+=1; b.z=max(10.0,b.z-1); a.x=1; a.z=(int(a.z)+1)%3; d.x=0; }
        }
        else if(phase==7) {
            if(back) a.x=1;
            else if(go) { a=float4(1,0,0,1); b=float4(0,0,50,0); d=0.0; }
        }
    }
    if(autoBoard && (a.x==2 || a.x==3)) {a.x=4; d.x=0;}
    return pos.x<1.0?a:(pos.x<2.0?b:(pos.x<3.0?d:e));
}
float4 SaveTaxi(float4 p:SV_Position) : SV_Target {return tex2Dfetch(Work,int2(int(p.x),0));}
float4 sheetAt(float2 p){return tex2Dlod(Sheet,float4(p/2048.0,0,0));}
bool insideRect(float2 p,float2 sizeXY){return all(p>=0.0) && all(p<sizeXY);}
float4 over(float4 bg,float4 fg){return float4(lerp(bg.rgb,fg.rgb,fg.a),max(bg.a,fg.a));}
// mode 0 integer, 1 rubles, 2 clock, 3 rating
float4 digits(float4 bg,float2 p,float scaleN,int number,int mode,bool dark)
{
    p/=scaleN;
    if(p.x<0 || p.y<0 || p.y>=46.0) return bg;
    int slot=int(p.x/23.0),glyph=0;
    if(mode==2) {
        if(slot>=5) return bg;
        glyph=slot==0?number/600:slot==1?(number/60)%10:slot==2?10:slot==3?(number/10)%6:number%10;
    } else if(mode==3) {
        if(slot>=3) return bg;
        glyph=slot==0?number/10:slot==1?13:number%10;
    } else {
        number=min(number,9999999);
        int n=number<10?1:number<100?2:number<1000?3:number<10000?4:number<100000?5:number<1000000?6:7;
        if(slot>n || (slot==n && mode==0))return bg;
        glyph=slot==n?11:(number/int(round(pow(10.0,float(max(0,n-slot-1))))))%10;
    }
    return over(bg,sheetAt(float2(36*glyph+5.5+p.x-23*slot,1499+(dark?52:0)+p.y)));
}
float4 DrawTaxi(float4 pos:SV_Position,float2 uv:TEXCOORD):SV_Target
{
    float4 bg=tex2Dlod(GameFrame,float4(uv,0,0));
    if(Calibrate) {
        float2 q=(uv-GPSTopLeft)*float2(BUFFER_WIDTH,BUFFER_HEIGHT);
        float2 edge=min(q,GPSSize*float2(BUFFER_WIDTH,BUFFER_HEIGHT)-q);
        if(all(edge>=0) && any(edge<2)) return float4(1,0.86,0,1);
        float2 m=abs((uv-MarkerPos)*float2(BUFFER_WIDTH,BUFFER_HEIGHT));
        if(min(m.x,m.y)<1.5 && max(m.x,m.y)<16 && max(m.x,m.y)>3) return float4(1,0.2,0.3,1);
        return bg;
    }
    float4 a=tex2Dfetch(Work,int2(0,0));
    float2 p=phoneXY(uv*float2(BUFFER_WIDTH,BUFFER_HEIGHT));
    if(a.w<0.5 || !insideRect(p,float2(360,640)))return bg;
    float4 b=tex2Dfetch(Work,int2(1,0)),d=tex2Dfetch(Work,int2(2,0));
    int phase=int(a.x);
    int page=phase==0?0:phase==1?1:phase==5?3:phase==6?4:2;
    float4 ui=sheetAt(p+float2(372*page,0));
    ui=digits(ui,p-float2(35,91),0.64,int(b.x),1,false);
    ui=digits(ui,p-float2(193,91),0.64,int(b.y),0,false);
    ui=digits(ui,p-float2(265,91),0.64,int(b.z),3,false);
    float2 q=p-float2(21,176);
    if(phase==1)ui=digits(ui,p-float2(184,143),0.50,int(ceil(max(0.0,45.0-d.x))),0,true);
    if(phase==1 && insideRect(q,float2(318,360))) {
        int row=int(q.y/120);
        q.y-=row*120;
        if(q.y<112)ui=over(ui,sheetAt(q+float2(row==int(a.y)?328:0,650+120*offer(row,int(a.z)))));
    }
    if(phase>=2 && phase<=4) {
        int job=int(d.y);
        float sx=1000+332*(phase-2);
        if(p.x>=21 && p.x<339) {
            if(p.y>=133 && p.y<176)ui=sheetAt(p-float2(21,133)+float2(sx,650));
            if(p.y>=541 && p.y<622)ui=over(ui,sheetAt(p-float2(21,541)+float2(sx,698)));
        }
        if(insideRect(q,float2(318,114)))ui=over(ui,sheetAt(q+float2(670,650+job*120)));
        q=p-float2(21,307);
        if(insideRect(q,float2(318,115))){
            float4 mapPanel=sheetAt(q+float2(1000,d.z>0?920:790));
            if(job>0 && d.z<0.5) mapPanel=sheetAt(q+float2(1670,800+(job-1)*125));
            if(d.z>0 && UseGPS){
                float2 sizePx=GPSSize*float2(BUFFER_WIDTH,BUFFER_HEIGHT);
                float2 rel=(q-float2(159,57.5))/min(318.0/sizePx.x,115.0/sizePx.y)/sizePx+0.5;
                mapPanel.rgb=all(rel>=0.0)&&all(rel<1.0)?tex2Dlod(GameFrame,float4(GPSTopLeft+rel*GPSSize,0,0)).rgb:float3(0.1,0.11,0.13);
            }
            ui=over(ui,mapPanel);
        }
        ui=digits(ui,p-float2(36,471),0.85,int(d.x),2,true);
        int fare=int(fareFor(job,phase==4?d.x:0.0));
        ui=digits(ui,p-float2(fare<1000?242:222,471),0.85,fare,1,true);
    }
    if(phase==5) {
        int paid=int(fareFor(int(d.y),d.x));
        ui=digits(ui,p-float2(paid<1000?131:115,354),1.42,paid,0,true);
        ui=digits(ui,p-float2(221,439),0.84,int(d.x),2,true);
    }
    if(phase==7){
        q=p-float2(21,146);
        if(insideRect(q,float2(318,476))){
            if(q.y<375 || q.y>=395)ui=over(ui,sheetAt(q+float2(1332,790)));
            ui=digits(ui,p-float2(277,382),0.72,int(b.w),0,true);
        }
    }
    return over(bg,ui);
}
technique CCD_Taxi < ui_label="Pro Taxi | Phone (F6)"; >
{
    pass Calculate { VertexShader=TaxiVS; PixelShader=StepTaxi; RenderTarget=CCDWork; }
    pass Save { VertexShader=TaxiVS; PixelShader=SaveTaxi; RenderTarget=CCDStore; }
    pass Display { VertexShader=TaxiVS; PixelShader=DrawTaxi; }
}
