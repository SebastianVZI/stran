#include "raylib.h"
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <string>
#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif
constexpr float CX=1800,CY=1320;
constexpr int MW=3600,MH=2640;
// Zvoki so lastni sintetizirani WAV posnetki.
class Audio {
    std::array<Sound,4> sounds{}; bool active=false;
public:
    void init(){InitAudioDevice();active=IsAudioDeviceReady();if(active){const char* paths[]={"assets/shot.wav","assets/hit.wav","assets/attack.wav","assets/supply.wav"};for(int i=0;i<4;i++)sounds[i]=LoadSound(paths[i]);}}
    void play(int i){if(active && sounds[i].frameCount)PlaySound(sounds[i]);}
    void close(){if(active){for(auto s:sounds)if(s.frameCount)UnloadSound(s);CloseAudioDevice();}}
};

constexpr int W=1100,H=760, TOP=110;
constexpr float PI_F=3.14159265f;
Vector2 add(Vector2 a,Vector2 b){return {a.x+b.x,a.y+b.y};}
Vector2 mul(Vector2 a,float s){return {a.x*s,a.y*s};}
float dist(Vector2 a,Vector2 b){return std::hypot(a.x-b.x,a.y-b.y);}
Vector2 direction(Vector2 a,Vector2 b){float d=dist(a,b);return d>0?Vector2{(b.x-a.x)/d,(b.y-a.y)/d}:Vector2{0,0};}
struct Station {
    Vector2 pos; int type; bool collected=false;
    void draw() const {
        const Color colors[]={SKYBLUE,GREEN,BLUE,ORANGE,GOLD};
        const char* names[]={"LADJA","HRANA/VODA","KISIK","STRELIVO","GORIVO"};
        DrawRectangleRounded({pos.x-29,pos.y-22,58,44},0.3f,6,colors[type]);
        DrawRectangleLines(int(pos.x-29),int(pos.y-22),58,44,WHITE);
        if(type==0) DrawTriangle({pos.x,pos.y-18},{pos.x-15,pos.y+15},{pos.x+15,pos.y+15},WHITE);
        if(collected) DrawText("OK",int(pos.x-12),int(pos.y-8),18,BLACK);
        DrawText(names[type],int(pos.x-MeasureText(names[type],14)/2),int(pos.y+27),14,WHITE);
    }
};
struct Bullet {Vector2 pos,vel; float life=1.6f;};
struct Monster {Vector2 pos; int hp=100; int kind=0; float phase=0;
    void draw() const {
        Color c=kind==0?RED:kind==1?ORANGE:VIOLET;
        if(kind==0)DrawCircleV(pos,13,c);else if(kind==1)DrawPoly(pos,3,17,phase*90,c);else DrawPoly(pos,6,19,0,c);
        DrawCircleV(add(pos,{-4,-3}),3,YELLOW);DrawCircleV(add(pos,{4,-3}),3,YELLOW);
        DrawRectangle(int(pos.x)-20,int(pos.y)-30,40,5,DARKGRAY);DrawRectangle(int(pos.x)-20,int(pos.y)-30,40*hp/100,5,GREEN);
    }};
struct SpawnPoint {Vector2 pos; float timer=2;};
// Trdna ovira: mnogokotnik je v celoti znotraj kolizijskega kroga.
class Obstacle {
public:
    Vector2 pos; float radius; int sides; float angle;
    bool blocks(Vector2 p,float r) const { return dist(pos,p)<radius+r; }
    void draw(int planet) const {
        const Color palette[]={BROWN,SKYBLUE,MAROON,BEIGE,SKYBLUE,DARKGREEN,VIOLET,GRAY,GOLD,DARKGREEN};
        Color c=palette[planet];
        DrawPoly(pos,sides,radius,angle,c);
        DrawPolyLines(pos,sides,radius,angle,DARKGRAY);
        DrawPoly(add(pos,{-radius*.16f,-radius*.18f}),sides,radius*.55f,angle,Fade(WHITE,.23f));
    }
};
// Razdalja tocke do daljice (tudi za varne koridorje in trke).
float segmentDistance(Vector2 p,Vector2 a,Vector2 b){
    float dx=b.x-a.x,dy=b.y-a.y, len=dx*dx+dy*dy;
    float t=len>0?std::clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/len,0.0f,1.0f):0;
    return dist(p,{a.x+t*dx,a.y+t*dy});
}
class Planet {
public:
    std::vector<Vector2> border;
    std::vector<Station> stations;
    std::vector<SpawnPoint> spawns;
    std::vector<Vector2> rocks;
    std::vector<Obstacle> obstacles;
    int index=0;
    const std::array<const char*,10> names={"Ares","Nereida","Vulkan","Titan","Krios","Aurora","Umbra","Zephyr","Helios","Gaia"};
    const std::array<Color,10> colors={Color{115,54,45,255},Color{25,85,110,255},Color{115,45,20,255},Color{90,75,45,255},Color{65,110,130,255},Color{55,95,65,255},Color{65,45,95,255},Color{95,85,120,255},Color{130,95,35,255},Color{40,105,65,255}};
    // Vsak planet ima drugacen mnogokotnik in razpored postaj.
    void load(int n){
        index=n; border.clear(); stations.clear(); spawns.clear(); rocks.clear(); obstacles.clear();
        for(int i=0;i<24;i++){
            float a=2*PI_F*i/24; float r=0.89f+0.09f*std::sin(i*2.7f+n*1.3f);
            border.push_back({CX+1680*r*std::cos(a),CY+1200*r*std::sin(a)});
        }
        // Postaje so v skupnem varnem jedru radialne mape: poti med njimi so prehodne.
        auto randomPoint=[](){return Vector2{CX+float(GetRandomValue(-960,960)),CY+float(GetRandomValue(-576,576))};};
        for(int i=0;i<5;i++){
            Vector2 p; bool ok;
            do {p=randomPoint();ok=walkable(p,80);for(auto &s:stations)if(dist(p,s.pos)<240)ok=false;}while(!ok);
            stations.push_back({p,i,false});
        }
        for(int i=0;i<2;i++){
            Vector2 p;bool ok;do{p=randomPoint();ok=walkable(p,40);for(auto &s:stations)if(dist(p,s.pos)<180)ok=false;for(auto &s:spawns)if(dist(p,s.pos)<350)ok=false;}while(!ok);
            spawns.push_back({p,2.0f+i*2});
        }
        for(int i=0;i<936;i++){Vector2 p={float(GetRandomValue(0,MW)),float(GetRandomValue(0,MH))};if(walkable(p,25))rocks.push_back(p);}
        // Prosti radialni koridorji od ladje do vseh postaj in gnezd.
        // Kandidat se zavrne, ce posega v koridor ali drugo oviro.
        for(int attempt=0;attempt<5000 && obstacles.size()<110;attempt++){
            Vector2 p={float(GetRandomValue(0,MW)),float(GetRandomValue(0,MH))};
            float r=float(GetRandomValue(20,65));
            if(!walkable(p,r+35))continue;
            bool safe=true;
            for(const auto& st:stations)
                if(segmentDistance(p,stations[0].pos,st.pos)<r+85) safe=false;
            for(const auto& sp:spawns)
                if(segmentDistance(p,stations[0].pos,sp.pos)<r+65) safe=false;
            if(safe) obstacles.push_back({p,r,GetRandomValue(3,8),float(GetRandomValue(0,359))});
        }
    }
    bool walkable(Vector2 p,float radius) const {
        if(!CheckCollisionPointPoly(p,border.data(),int(border.size())))return false;
        for(size_t i=0;i<border.size();i++){
            Vector2 a=border[i],b=border[(i+1)%border.size()];
            float dx=b.x-a.x,dy=b.y-a.y;
            float t=std::clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/(dx*dx+dy*dy),0.0f,1.0f);
            if(dist(p,{a.x+t*dx,a.y+t*dy})<radius)return false;
        }
        for(const auto& o:obstacles)if(o.blocks(p,radius))return false;
        return true;
    }
    void draw() const {

        // Radialni mnogokotnik je zvezdasto konveksen glede na sredisce.
        for(size_t i=0;i<border.size();i++)DrawTriangle({CX,CY},border[(i+1)%border.size()],border[i],colors[index]);
        // Razlicni vzorci povrsja: led, sipine, lava, skale in rastje.
        for(auto p:rocks){float r=5+int(p.x+p.y)%18;switch(index){
            case 1: case 4: DrawLineEx(p,add(p,{r*2,-r}),3,Fade(SKYBLUE,.55f));break;
            case 2: DrawLineEx(p,add(p,{r*2,r}),5,Fade(ORANGE,.65f));break;
            case 3: case 8: DrawEllipse(int(p.x),int(p.y),r*2,r/3,Fade(GOLD,.3f));break;
            case 5: case 9: DrawCircleV(p,r,Fade(DARKGREEN,.5f));break;
            default: DrawPoly(p,5,r,30,Fade(index==6?VIOLET:DARKGRAY,.5f));break;
        }}
        for(size_t i=0;i<border.size();i++){
            Vector2 a=border[i],b=border[(i+1)%border.size()];
            DrawLineEx(a,b,13,DARKGRAY);
            Vector2 m=mul(add(a,b),0.5f),out=direction({CX,CY},m);
            DrawTriangle(a,add(m,mul(out,28)),b,GRAY);
        }
        for(const auto& o:obstacles)o.draw(index);
        for(auto s:spawns){DrawCircleV(s.pos,19,MAROON);DrawCircleLines(int(s.pos.x),int(s.pos.y),19,RED);}
        for(auto &s:stations)s.draw();
    }
};
class Player {
public:
    Vector2 pos={CX,CY}, aim={1,0}; int health=100,ammo=35; float cooldown=0, immunity=0, regen=0;
    void update(float dt,const Planet& p,std::vector<Bullet>& bullets,Audio& audio){
        immunity=std::max(0.0f,immunity-dt);regen+=dt;while(regen>=5){health=std::min(100,health+5);regen-=5;}
        Vector2 v={float(IsKeyDown(KEY_D)-IsKeyDown(KEY_A)),float(IsKeyDown(KEY_S)-IsKeyDown(KEY_W))};
        if(v.x||v.y){Vector2 step=mul(direction({0,0},v),190*dt);Vector2 x={pos.x+step.x,pos.y};if(p.walkable(x,14))pos=x;Vector2 y={pos.x,pos.y+step.y};if(p.walkable(y,14))pos=y;}
        // Kamera je centrirana na trenutni polozaj po premiku.
        Camera2D view{}; view.target=pos; view.offset={W/2.0f,(H+TOP)/2.0f}; view.zoom=1;
        Vector2 mouseWorld=GetScreenToWorld2D(GetMousePosition(),view);
        if(dist(pos,mouseWorld)>0.01f)aim=direction(pos,mouseWorld);
        cooldown-=dt;
        if(IsKeyDown(KEY_SPACE)&&ammo>0&&cooldown<=0){bullets.push_back({pos,mul(aim,460),1.6f});audio.play(0);ammo--;cooldown=0.22f;}
    }
    void draw() const {DrawCircleV(pos,15,SKYBLUE);DrawCircleV(pos,9,WHITE);DrawLineEx(pos,add(pos,mul(aim,23)),5,LIGHTGRAY);}
};
class Game {
    enum class State{Menu,Playing,Paused,Won,Lost}; State state=State::Menu;
    Audio audio; Camera2D camera{}; RenderTexture2D scene{}; Planet planet; Player player; std::vector<Bullet> bullets; std::vector<Monster> monsters;
    int level=0; float remaining=300,elapsed=0,messageTime=0; std::string message,loss;
    void startLevel(){planet.load(level);player=Player{};player.pos=planet.stations[0].pos;bullets.clear();monsters.clear();remaining=300;elapsed=0;messageTime=0;}
    void notify(const char* s){message=s;messageTime=3;}
    bool ready() const {for(auto &s:planet.stations)if(s.type&&!s.collected)return false;return true;}
    void interact(){
        for(auto &s:planet.stations){if(dist(player.pos,s.pos)>48)continue;
            if(s.type==0){if(!ready()){notify("Najprej zberi vse zaloge!");return;}if(++level==10)state=State::Won;else startLevel();return;}
            if(s.collected){notify("Zaloga je ze zbrana.");return;}
            s.collected=true;audio.play(3);
            if(s.type==1)player.health=std::min(100,player.health+35);
            if(s.type==3)player.ammo+=45;
            notify("Zaloga zbrana!");return;
        }notify("Priblizaj se postaji.");
    }
    void update(float dt){
        if(state==State::Paused){if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_ENTER))state=State::Playing;return;}
        if(state==State::Playing&&IsKeyPressed(KEY_ESCAPE)){state=State::Paused;return;}
        if(state!=State::Playing){if(IsKeyPressed(KEY_ENTER)){level=0;startLevel();state=State::Playing;}return;}
        remaining-=dt;elapsed+=dt;messageTime-=dt;
        if(remaining<=0){loss="Zmanjkalo je casa.";state=State::Lost;return;}
        player.update(dt,planet,bullets,audio);
        // Dve neodvisni mesti pojavljanja; tezavnost narasca.
        for(auto &s:planet.spawns){s.timer-=dt;if(s.timer<=0){if(monsters.size()<35)monsters.push_back({s.pos,100,GetRandomValue(0,2),0});s.timer=std::max(3.0f,9.0f-level*0.55f);}}
        // Skupni cas nedotakljivosti preprecuje socasne poskodbe vec posasti.
        for(auto &m:monsters){
            m.phase+=dt;float d=dist(m.pos,player.pos);Vector2 v=direction(m.pos,player.pos);
            float speed=(m.kind==0?65:m.kind==1?105:45)+level*5;
            if(m.kind==1&&d>45){float a=0.65f*std::sin(m.phase*5);v={v.x*std::cos(a)-v.y*std::sin(a),v.x*std::sin(a)+v.y*std::cos(a)};}
            if(m.kind==2)speed*=std::fmod(m.phase,2.0f)<0.6f?2.4f:0.65f;
            if(d>25){
                // Poskusi obvoz po obeh straneh, ce je neposredna pot zaprta.
                for(float a:{0.f,0.5f,-0.5f,1.f,-1.f,1.5f,-1.5f,2.f,-2.f}){
                    Vector2 dir={v.x*std::cos(a)-v.y*std::sin(a),v.x*std::sin(a)+v.y*std::cos(a)};
                    Vector2 next=add(m.pos,mul(dir,speed*dt));
                    if(planet.walkable(next,19)){m.pos=next;break;}
                }
            }
            if(dist(m.pos,player.pos)<32&&player.immunity<=0&&planet.walkable(mul(add(m.pos,player.pos),0.5f),1)){player.health-=10;player.immunity=1;audio.play(2);}
        }
        // Majhni podkoraki preprecujejo preskok tankih ovir in zadetkov.
        for(auto &b:bullets){
            float travel=std::min(dt,b.life); b.life-=dt;
            int steps=std::max(1,int(std::ceil(std::hypot(b.vel.x,b.vel.y)*travel/3)));
            for(int i=0;i<steps;i++){
                b.pos=add(b.pos,mul(b.vel,travel/steps));
                if(!planet.walkable(b.pos,4)){b.life=0;break;}
                bool hit=false;
                for(auto &m:monsters)if(m.hp>0&&dist(b.pos,m.pos)<(m.kind==2?23: m.kind==1?21:17)){
                    m.hp-=25;audio.play(1);b.life=0;hit=true;break;
                }
                if(hit)break;
            }
        }
        bullets.erase(std::remove_if(bullets.begin(),bullets.end(),[](const Bullet& b){return b.life<=0;}),bullets.end());
        monsters.erase(std::remove_if(monsters.begin(),monsters.end(),[](const Monster& m){return m.hp<=0;}),monsters.end());
        if(player.health<=0){loss="Orion je izgubil vse zdravje.";state=State::Lost;return;}
        if(IsKeyPressed(KEY_E))interact();
    }
    void centered(const char* s,int y,int size,Color c){DrawText(s,(W-MeasureText(s,size))/2,y,size,c);}
    void draw(){
        if(state!=State::Playing&&state!=State::Paused){ClearBackground({12,18,35,255});for(int i=0;i<100;i++)DrawCircle((i*137)%W,(i*83)%H,1,GRAY);
            centered(state==State::Menu?"ORION - VRNITEV NA ZEMLJO":state==State::Won?"ZMAGA! Orion je na Zemlji.":"KONEC IGRE",220,36,SKYBLUE);
            centered(state==State::Lost?loss.c_str():"Zberi zaloge in se vrni na ladjo.",290,22,WHITE);
            centered("WASD: premik | SPACE: strel proti miski | E: postaja",350,20,LIGHTGRAY);centered("ENTER - zacni / ponovno igraj",410,24,GOLD);return;}
        // Svet se izrise v teksturo; ponoci se prikaze samo krozni izrez.
        camera.target=player.pos;camera.offset={W/2.0f,(H+TOP)/2.0f};camera.zoom=1;
        float phase=std::fmod(elapsed,60.0f);
        ClearBackground(BLACK);
        if(phase<30)DrawTextureRec(scene.texture,{0,0,float(W),-float(H)},{0,0},WHITE);
        else {
            // Vodoravni pasovi po eno slikovno piko tvorijo natancen krozni izrez.
            constexpr int radius=125;int cx=int(camera.offset.x),cy=int(camera.offset.y);
            for(int y=-radius;y<=radius;y++){int dx=int(std::sqrt(float(radius*radius-y*y)));int x=cx-dx,sy=cy+y;
                DrawTexturePro(scene.texture,{float(x),float(H-1-sy),float(2*dx+1),1},{float(x),float(sy),float(2*dx+1),1},{0,0},0,WHITE);}
        }
        DrawRectangle(0,0,W,TOP,{13,20,34,255});
        DrawText(TextFormat("PLANET %d/10: %s",level+1,planet.names[level]),20,12,24,SKYBLUE);
        int sec=int(std::ceil(remaining));DrawText(TextFormat("CAS %02d:%02d   STRELIVO %d   %s",sec/60,sec%60,player.ammo,phase>=30?"NOC":"DAN"),520,15,20,WHITE);
        DrawText(TextFormat("ZDRAVJE %d",player.health),20,48,18,WHITE);DrawRectangle(20,73,180,13,DARKGRAY);DrawRectangle(20,73,int(180*player.health/100.0f),13,GREEN);
        const char* labels[]={"","Hrana/voda","Kisik","Strelivo","Gorivo"};for(int i=1;i<=4;i++)DrawText(TextFormat("%s: %s",labels[i],planet.stations[i].collected?"OK":"MANJKA"),230+(i-1)*215,62,16,planet.stations[i].collected?GREEN:LIGHTGRAY);
        if(messageTime>0)centered(message.c_str(),115,22,GOLD);
        if(ready())centered("Vse zaloge zbrane - vrni se na ladjo!",H-30,20,GOLD);
        // Mini zemljevid namerno ne razkriva drugih postaj.
        DrawRectangle(W-244,H-194,234,184,{15,22,35,255});
        DrawText("MINI ZEMLJEVID",W-232,H-186,14,WHITE);
        auto mini=[](Vector2 p){return Vector2{W-232+p.x*210.0f/MW,H-163+p.y*154.0f/MH};};
        for(size_t i=0;i<planet.border.size();i++)DrawLineEx(mini(planet.border[i]),mini(planet.border[(i+1)%planet.border.size()]),2,GRAY);
        DrawCircleV(mini(planet.stations[0].pos),5,GOLD);DrawCircleV(mini(player.pos),4,SKYBLUE);
        DrawText("Orion / ladja",W-232,H-18,12,LIGHTGRAY);
        if(state==State::Paused){DrawRectangle(0,0,W,H,Fade(BLACK,.8f));centered("PREMOR",270,42,SKYBLUE);centered("ESC / ENTER - nadaljuj",340,24,WHITE);}
    }
    void frame(){
        update(std::min(GetFrameTime(),0.05f));
        if(state==State::Playing||state==State::Paused){
            camera.target=player.pos;camera.offset={W/2.0f,(H+TOP)/2.0f};camera.zoom=1;
            BeginTextureMode(scene);ClearBackground({20,24,35,255});BeginMode2D(camera);
            planet.draw();for(auto &m:monsters)m.draw();for(auto &b:bullets)DrawCircleV(b.pos,4,YELLOW);player.draw();
            EndMode2D();EndTextureMode();
        }
        BeginDrawing();draw();EndDrawing();
    }
public:
    void run(){InitWindow(W,H,"ORION 3.0 - Vrnitev na Zemljo");SetExitKey(KEY_NULL);SetTargetFPS(60);audio.init();scene=LoadRenderTexture(W,H);
#ifdef __EMSCRIPTEN__
        emscripten_set_main_loop_arg([](void* p){static_cast<Game*>(p)->frame();},this,0,1);
#else
        while(!WindowShouldClose())frame();UnloadRenderTexture(scene);audio.close();CloseWindow();
#endif
    }
};
int main(){static Game game;game.run();return 0;}
