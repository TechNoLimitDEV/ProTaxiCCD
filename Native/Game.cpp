#include "Lighting.h"
#include "Fleet.h"
#include <fstream>
#include <filesystem>
#include <cstdlib>
#include <cstdio>
static Font font;
static const Color bg={10,19,32,226},accent={98,187,255,255};
static void label(std::string t,int x,int y,int size=20,Color c=RAYWHITE){
    DrawTextEx(font,t.c_str(),{float(x),float(y)},float(size),.4f,c);
}
static void panel(int x,int y,int w,int h,Color c=bg){
    DrawRectangleRounded({float(x),float(y),float(w),float(h)},.14f,10,c);
}
static void scene(Service& s,District& city){
    rlDisableBackfaceCulling();
    DrawPlane({0,-.17f,0},{3500,3500},{22,32,42,255});
    city.draw();
    for(double n=9;n<s.map.length;n+=31){
        for(int side:{-1,1}){
            auto p=s.map.at(n,13*side),q=s.map.at(n,9*side);
            DrawCylinder(vec(p),.065f,.115f,9,10,GRAY);
            DrawCylinderEx(vec(p,9),vec(q,9),.075f,.07f,8,GRAY);
            DrawSphere(vec(q,8.94),.22f,{255,243,216,255});
        }
    }
    auto post=s.post;
    box(post.x,1.35,post.z-2.8,4,2.7,2.5,navy);
    box(post.x,1.5,post.z-1.53,3.54,.95,.06,gold);
    box(post.x,2.75,post.z-2.8,4.4,.15,3,whiteCar);
    if(!s.driving){
        auto p=s.person;
        for(float k:{-.17f,.17f})box(p.x+k,.43f,p.z,.19f,.86f,.26f,navy);
        box(p.x,1.16f,p.z,.54f,.69f,.35f,navy);
        box(p.x,1.24f,p.z,.56f,.3f,.37f,LIME);
        DrawSphere(vec(p,1.68),.207f,{201,160,129,255});
        DrawCylinder(vec(p,1.78),.244,.2,.11,12,navy);
        if(s.kit)for(int j=0;j<6;j++)box(p.x+.36,1.1+j*.1,p.z,.07,.105,.07,j%2?WHITE:BLACK);
    }
    rlEnableBackfaceCulling();
}
static void transport(Service& s,traffic::Fleet& fleet,Camera3D cam,float day){
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    fleet.begin(cam,day);
    for(auto& d:s.cars){
        Point p=s.pos(d);
        double range=(p-s.actor()).length();
        if(range>360)continue;
        auto dir=(s.map.at(d.s+.7)-s.map.at(d.s)).unit()*d.direction;
        Color paints[]={{181,187,190,255},{90,101,122,255},{238,173,29,255},{45,51,60,255},{138,61,60,255},{237,240,246,255}};
        auto& car=d.bus()?fleet.bus:fleet.civil[d.id%2][range>40];
        fleet.draw(car,p,dir,paints[d.id%6],float(d.s*d.direction),0,0,0,d.v<2,false,d.lane>.2&&int(s.clock*2)%2,true);
    }
    bool pulse=int(s.clock*2)%2;
    float flash=s.beacon?(int(s.clock*7)%2?1.f:-1.f):0.f;
    fleet.draw(fleet.police[s.crossover],s.car,s.forward(),whiteCar,float(s.spin),float(s.steer*.45),float(s.lid),flash,s.brake>0,pulse&&(s.indicator<0||s.emergency),pulse&&(s.indicator>0||s.emergency),s.headlights);
    rlEnableBackfaceCulling();
}
static const char* task[]={
 "E   Принять смену у поста", "Подойдите к багажнику  •  T открыть  /  G взять комплект",
 "F   Сесть за руль  •  Проехать 35 м", "Водитель съезжает вправо. Остановитесь рядом",
 "F   Выйти, подойти к водителю  •  E представиться", "E   Объяснить причину проверки",
 "E   Запросить документы", "E   Сверить сведения по планшету",
 "E   Предложить игровой тест", "1   Отпустить    2   Материалы    3   Вызвать медиков",
 "Вернуть машину к посту, выйти и нажать E"
};
static const char* notice[]={"","Рубеж-4  /  Проверка по ориентировке","Ближе к попутному автомобилю","Сигнал принят","Проверка завершена обоснованно  +3","Жалоба за ошибочное решение  −10","Отчёт о смене сохранён"};
static std::string objective(const Service& s){
    if(s.phase==Phase::Brief)return std::string("E   Принять смену      V   Машина   /   ")+(s.crossover?"Кроссовер":"Лифтбек");
    if(s.trunk&&s.kit)return "T   Закрыть багажник   /   F   Сесть";
    if(s.phase==Phase::Patrol){
        if(!s.driving&&s.metres<35)return task[2];
        if(s.metres<35)return "WASD   Патрулируйте набережную  •  Пробел  тормоз";
        if(!s.call)return "R   Принять ориентировку по рации";
        return s.driving?"B   Маяки   /   H   Остановить попутную машину":"H   Подать сигнал жезлом";
    }
    return task[(int)s.phase];
}
static void remote(Service& s,int w,int h){
    int x=w-129,y=h-123;
    panel(x-83,y-104,166,212,{2,13,39,242});panel(x-77,y-98,154,200,{36,75,157,255});
    panel(x-72,y-94,144,191,{12,44,114,255});
    label("ДПС    /    04",x-41,y-85,15);
    const char* name[]={"B  МАЯК","N  СГУ","R  РАЦИЯ","H  СТОП"};
    bool on[]={s.beacon,s.siren,s.call,s.target>=0};
    Action buttons[]={Action::Beacon,Action::Siren,Action::Radio,Action::Stop};
    for(int i=0;i<4;i++){
        int a=x+(i%2?35:-35),b=y-43+64*(i/2);
        DrawCircle(a,b,21,{7,19,47,255});DrawCircle(a,b,17,on[i]?(i%2?redLamp:blueLamp):RAYWHITE);
        DrawCircle(a-3,b-4,9,Fade(WHITE,.36f));
        label(name[i],a-28,b+23,12);
        if(CheckCollisionPointCircle(GetMousePosition(),{float(a),float(b)},21)&&IsMouseButtonPressed(MOUSE_LEFT_BUTTON))s.act(buttons[i]);
    }
    DrawCircle(x,y+76,5,s.beacon?SKYBLUE:GRAY);
}
static Point bookmark;
static bool marked=false;
static void mapView(Service& s,bool full,int w,int h){
    int side=full?std::min(w-100,h-120):186;
    int x=full?(w-side)/2:23,y=full?48:h-223;
    double zoom=full?side/6700.:.55;
    Point center=full?Point{1341,-1379}:s.actor();
    panel(x-5,y-5,side+10,side+10);
    if(full && IsMouseButtonPressed(MOUSE_LEFT_BUTTON)){
        Vector2 mouse=GetMousePosition();
        if(CheckCollisionPointRec(mouse,{float(x),float(y),float(side),float(side)})){
            bookmark=center+Point{(mouse.x-x-side/2)/zoom,(mouse.y-y-side/2)/zoom};
            double nearest=12./zoom;
            for(auto& pin:s.map.pins)if(pin.kind=='D' && (pin.p-bookmark).length()<nearest){
                bookmark=pin.p;break;
            }
            marked=true;
        }
    }
    if(full && IsMouseButtonPressed(MOUSE_RIGHT_BUTTON))marked=false;
    BeginScissorMode(x,y,side,side);
    auto screen=[&](Point a){return Vector2{float(x+side/2+(a.x-center.x)*zoom),float(y+side/2+(a.z-center.z)*zoom)};};
    for(auto& line:s.map.roads){
        if(!full&&(line[0]-center).length()>800)continue;
        for(size_t j=1;j<line.size();j++)DrawLineEx(screen(line[j-1]),screen(line[j]),full?1:2,{73,95,115,255});
    }
    for(size_t i=1;i<s.map.axis.size();i++)DrawLineEx(screen(s.map.axis[i-1]),screen(s.map.axis[i]),4,accent);
    for(auto& pin:s.map.pins)if(pin.kind!='E')DrawCircleV(screen(pin.p),pin.kind=='D'?5:1.55f,pin.kind=='D'?blueLamp:gold);
    for(auto& v:s.cars)DrawCircleV(screen(s.pos(v)),2,LIGHTGRAY);
    DrawCircleV(screen(s.dest()),6,RED);DrawCircleV(screen(s.actor()),4,WHITE);
    if(marked){
        DrawCircleLinesV(screen(bookmark),10,LIME);
        DrawLineEx(screen(s.actor()),screen(bookmark),1.6f,LIME);
    }
    EndScissorMode();
    if(full){
        panel(x-5,y+side,side+10,50);
        label("Синие — полиция по OSM  •  Золотые — торговля и кафе",x+5,y+side+4,15);
        label("ЛКМ  метка    ПКМ  убрать    M  закрыть",x+5,y+side+24,15,accent);
    }
    label("© OpenStreetMap contributors  /  ODbL  •  openstreetmap.org/copyright",20,h-23,13,LIGHTGRAY);
}
static std::filesystem::path profile(){
#ifdef _WIN32
    auto p=std::filesystem::path(_wgetenv(L"LOCALAPPDATA"))/"DPS-Simulator";
#else
    auto p=std::filesystem::temp_directory_path()/"DPS-Simulator";
#endif
    std::filesystem::create_directories(p);return p/"career.txt";
}
static void hud(Service& s,bool full,int w,int h,Camera3D cam){
    panel(22,20,660,94);
    label("ПРЕСНЯ    /    СМЕНА  "+std::to_string(s.career.shifts+1)+"       22:40       РЕПУТАЦИЯ   "+std::to_string(s.career.rep),42,34,17,accent);
    label(objective(s),42,66,21);
    label("M   Карта    •    F2   Дождь    •    Esc   Выход",w-391,30,17);
    if(s.driving&&!full){
        remote(s,w,h);
        panel(229,h-126,162,88);
        label(std::to_string(int(std::abs(s.speed)*3.6))+" км/ч",245,h-119,32);
        label(std::to_string(int(s.fuel))+" л   /   F  выход",246,h-74,16,accent);
    }
    auto dest=s.dest();
    auto po=GetWorldToScreen(vec(dest,3),cam);
    if((dest-s.actor()).length()>2){
        label("◆  "+std::to_string(int((dest-s.actor()).length()))+" м",std::clamp(int(po.x),20,w-170),std::clamp(int(po.y),130,h-210),22,gold);
    }
    if(s.msgTime>0)label(notice[s.alert],40,130,21,gold);
    if(!full&&s.target>=0&&s.phase>=Phase::Tablet){
        auto& v=s.cars[s.target];
        int x=w/2-285,y=h/2-123;
        panel(x,y,570,246);
        label("ДПС    /    ИГРОВОЙ ОБРАЗЕЦ",x+22,y+17,18,accent);
        const char* names[]={"Ирина Волкова","Антон Кедров","Олег Серов","Елена Зимина"};
        label(std::string(names[v.id%4])+"    •    SIM-"+std::to_string(500+v.id),x+22,y+55,24);
        label(std::string("ВУ  B     до ")+(v.expired()?"2024":"2030")+"      СТС  SIM-"+std::to_string(500+v.id),x+22,y+95,21);
        label("ОСАГО  •  электронный полис     /     2027",x+22,y+125,19);
        if(s.phase!=Phase::Tablet)label(v.expired()?"База  /  Срок действия ВУ истёк":"База  /  Данные совпадают, ВУ действительно",x+22,y+162,19,accent);
        if(v.nervous())label(s.phase==Phase::Decision?(v.refuses()?"Отказ  •  требуется направление":v.needsReferral()?"Повторная проверка у медиков":"Тест отрицательный"):"Водитель говорит сбивчиво",x+22,y+197,18,gold);
    }
    mapView(s,full,w,h);
}
int main(int argc,char** argv){
    bool capture=argc>1&&std::string(argv[1])=="--capture";
    if(!capture)ChangeDirectory(GetApplicationDirectory());
    City c;std::ifstream in("Presnya.dps");
    if(!c.read(in))return 2;
    SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_WINDOW_RESIZABLE);
    InitWindow(1440,810,"DPS SIMULATOR | Moscow — Test Range");SetWindowMinSize(1024,640);SetTargetFPS(60);
    int chars[512],count=0;
    for(int i=32;i<127;i++)chars[count++]=i;
    for(int i=1024;i<1280;i++)chars[count++]=i;
    for(int i:{8226,8212,169,8722,9670})chars[count++]=i;
#ifdef _WIN32
    const char* path="C:/Windows/Fonts/segoeui.ttf";
#else
    const char* path="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
#endif
    font=LoadFontEx(path,44,chars,count);SetTextureFilter(font.texture,TEXTURE_FILTER_BILINEAR);
    District district;district.create(c);traffic::Fleet fleet;fleet.init();Lighting lighting;lighting.init(district);Service s(c);
    auto& r=s.career;std::ifstream save(profile());save>>r.shifts>>r.good>>r.complaints>>r.rep;save.close();
    if(capture){s.act(Action::Use);s.person=s.boot();s.act(Action::Trunk);s.act(Action::Take);s.act(Action::Trunk);s.act(Action::Enter);s.act(Action::Beacon);}
    bool full=false;
    float orbit=.43f,dist=6.1f;
    InitAudioDevice();Sound tone{};bool audio=IsAudioDeviceReady();
    if(audio){
        std::vector<short> samples(44100);
        for(int i=0;i<44100;i++)samples[i]=short(3600*std::sin(2*PI*780*i/44100.-220*std::cos(2*PI*i/44100.)));
        Wave wave{44100,44100,16,1,samples.data()};tone=LoadSoundFromWave(wave);
    }
    int frame=0;
    while(!WindowShouldClose()){
        float dt=capture?.016f:std::min(GetFrameTime(),.05f);
        if(!full&&s.phase==Phase::Brief&&IsKeyPressed(KEY_V))s.crossover=!s.crossover;
        if(!full&&s.driving){
            if(IsKeyPressed(KEY_L))s.headlights=!s.headlights;
            if(IsKeyPressed(KEY_X))s.emergency=!s.emergency;
            if(IsKeyPressed(KEY_Z))s.indicator=s.indicator==-1?0:-1;
            if(IsKeyPressed(KEY_C))s.indicator=s.indicator==1?0:1;
        }
        if(IsKeyPressed(KEY_M))full=!full;
        if(!full&&s.driving&&IsKeyPressed(KEY_HOME)&&std::abs(s.speed)<.5){double n=c.nearest(s.car);auto v=(c.at(n+1)-c.at(n)).unit()*(s.phase==Phase::Return?-1:1);s.car=c.at(n,s.phase==Phase::Return?-9:9);s.yaw=std::atan2(v.z,v.x);orbit=0;}
        if(IsKeyPressed(KEY_F2))s.rain=!s.rain;
        if(!full&&IsMouseButtonDown(MOUSE_RIGHT_BUTTON))orbit+=GetMouseDelta().x*.006f;
        dist=std::clamp(dist-GetMouseWheelMove(),4.f,14.f);
        if(!full){
            int keys[]={KEY_E,KEY_T,KEY_G,KEY_F,KEY_B,KEY_N,KEY_R,KEY_H,KEY_ONE,KEY_TWO,KEY_THREE};
            for(int i=0;i<11;i++)if(IsKeyPressed(keys[i]))s.act(Action(i));
            double gas=IsKeyDown(KEY_W)-IsKeyDown(KEY_S),turn=IsKeyDown(KEY_D)-IsKeyDown(KEY_A);
            auto view=Point{std::cos(s.yaw+orbit),std::sin(s.yaw+orbit)};
            s.step(dt,gas,turn,IsKeyDown(KEY_SPACE),view*gas+view.right()*turn);
        }
        if(audio && s.siren && !IsSoundPlaying(tone))PlaySound(tone);
        if(audio && !s.siren && IsSoundPlaying(tone))StopSound(tone);
        double ang=s.yaw+orbit;
        Point eye=s.actor()-Point{std::cos(ang),std::sin(ang)}*(s.driving?dist:5.2);
        Camera3D cam{vec(eye,s.driving?2.54:3.1),vec(s.actor(),1.08),{0,1,0},float(48+std::abs(s.speed)*.32),CAMERA_PERSPECTIVE};
        if(capture&&frame>=8&&frame<=10){
            auto& d=s.cars[6];auto v=(c.at(d.s+1)-c.at(d.s)).unit();
            cam.position=vec(s.pos(d)+v*10+v.right()*13,4.0);cam.target=vec(s.pos(d),1.6);
        }
        BeginDrawing();ClearBackground({12,19,36,255});
        int w=GetScreenWidth(),h=GetScreenHeight();
        DrawRectangleGradientV(0,0,w,h/2,{7,13,29,255},{69,82,107,255});
        BeginMode3D(cam);lighting.begin(s,cam);scene(s,district);EndShaderMode();transport(s,fleet,cam,.2f);EndMode3D();
        if(s.rain)for(int i=0;i<145;i++){
            int y=(i*679+int(s.clock*600))%h,x=(i*367+y/8)%w;
            DrawLine(x,y,x+1,y+9,{192,217,244,58});
        }
        if(!capture||frame<=7)hud(s,full,w,h,cam);
        EndDrawing();
        if(capture && frame==4){TakeScreenshot("patrol.png");full=true;}
        if(capture && frame==7){TakeScreenshot("map.png");full=false;orbit=.69f;}
        if(capture && frame==10){TakeScreenshot("bus.png");s.crossover=true;dist=5.f;}
        if(capture && frame==13){TakeScreenshot("crossover.png");s.crossover=false;orbit=2.46f;}
        if(capture && frame==16){TakeScreenshot("liftback.png");break;}
        ++frame;
    }
    if(!capture)std::ofstream(profile())<<r.shifts<<' '<<r.good<<' '<<r.complaints<<' '<<r.rep;
    if(audio){UnloadSound(tone);CloseAudioDevice();}
    fleet.close();UnloadMesh(district.mesh);UnloadMaterial(district.surface);UnloadFont(font);CloseWindow();return 0;
}
