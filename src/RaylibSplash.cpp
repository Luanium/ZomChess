#include "Localization.h"
#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include "EmbeddedAssets.h"
#include "GameConstants.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <cstring>

namespace {
constexpr Color bg{17,21,19,255}, ink{220,222,204,255}, olive{158,174,113,255},
    muted{145,153,130,255}, rust{182,99,77,255}, line{67,78,59,255};
constexpr float splashDuration=12.f;
struct Intro {
    bool vi=localization::loadLanguage();
    int stage=0;
    float elapsed=0;
    Texture2D logo{};
    int journalLine=0,journalChar=0;
    float nextKey=.45f;
    static constexpr const char* journal[]={
        "I stopped counting the days. The streets belong to the dead now.",
        "They cannot see me, but somehow they follow my scent.",
        "Every morning I count my rounds. Every night I count the ones I lost.",
        "The weather keeps changing. Even the ground is no longer safe.",
        "Sometimes a voice answers on the radio. Nobody is coming for me.",
        "If you are reading this, take what I left. Make every move count.",
        "I can hear them outside again. I should..."
    };
    void advanceJournal(){
        if(journalLine>=7||elapsed<nextKey)return;
        const auto localized=localization::translate(journal[journalLine],vi);
        const char* current=localized.c_str();
        if(journalChar==int(std::strlen(current))){
            if(journalLine==6)return;
            ++journalLine;journalChar=0;nextKey=elapsed+.55f;
            return;
        }
        char ch=current[journalChar++];
        while((static_cast<unsigned char>(current[journalChar])&0xc0)==0x80)++journalChar;
        AudioManager::getInstance().playSound((journalChar+journalLine)%3==0?"typing_key_b":"typing_key");
        float delay=.072f+.055f*(.5f+.5f*std::sin(journalChar*2.39f+journalLine));
        if(ch=='.'||ch==',')delay+=.40f;
        if(journalChar%19==0)delay+=.28f;
        if(journalChar==int(std::strlen(current)))delay+=.60f;
        nextKey=elapsed+delay;
    }
    void init(){
        Image im=LoadImageFromMemory(".png",zomchess_icon_png,int(zomchess_icon_png_len));
        if(im.data){logo=LoadTextureFromImage(im);UnloadImage(im);SetTextureFilter(logo,TEXTURE_FILTER_BILINEAR);}
    }
    void release(){if(logo.id)UnloadTexture(logo);logo={};}
    bool tick(float dt){
        elapsed+=dt;
        if(GetKeyPressed()!=0||IsMouseButtonPressed(MOUSE_BUTTON_LEFT)||(stage==0&&elapsed>=splashDuration)){
            while(GetKeyPressed()!=0){}
            ++stage;elapsed=0;
        }
        if(stage==1)advanceJournal();
        return stage>=2;
    }
    void draw(Font font) const {
        const float W=GetScreenWidth(),H=GetScreenHeight();
        const float scale=std::min(W/1400.f,H/654.f);
        const float ox=(W-1400*scale)/2,oy=(H-654*scale)/2;
        auto point=[&](float x,float y){return Vector2{ox+x*scale,oy+y*scale};};
        auto rect=[&](float x,float y,float w,float h){return Rectangle{ox+x*scale,oy+y*scale,w*scale,h*scale};};
        auto text=[&](const char* s,float x,float y,float size,Color c){auto localized=localization::translate(s,vi);DrawTextEx(font,localized.c_str(),point(x,y),size*scale,1*scale,c);};
        auto center=[&](const char* s,float x,float y,float size,Color c){
            auto localized=localization::translate(s,vi);
            float w=MeasureTextEx(font,localized.c_str(),size*scale,scale).x/scale;
            text(s,x-w/2,y,size,c);
        };
        auto cursor=[&](const std::string& part,float x,float y,float size,Color color){
            if(std::fmod(elapsed,.8f)<.4f){
                float w=MeasureTextEx(font,part.c_str(),size*scale,scale).x/scale;
                DrawRectangleRec(rect(x+w+3,y+2,7,size),color);
            }
        };
        BeginDrawing();ClearBackground(bg);
        for(int x=0;x<=1400;x+=32)DrawLineV(point(x,0),point(x,654),Color{33,42,34,255});
        for(int y=0;y<=654;y+=32)DrawLineV(point(0,y),point(1400,y),Color{33,42,34,255});
        DrawRectangleLinesEx(rect(32,32,1336,590),scale,line);
        DrawRectangleRec(rect(32,32,1336,3),olive);
        text("ZC // TACTICAL SURVIVAL",52,48,17,olive);
        if(stage==0){
            // Radar is decorative, independent of simulation and RNG.
            DrawRectangleRec(rect(996,130,348,344),Color{25,31,27,255});
            DrawRectangleLinesEx(rect(996,130,348,344),scale,line);
            text("SECTOR SCAN",1016,148,18,olive);
            Vector2 c=point(1170,306);float radius=128*scale;
            for(int i=1;i<=4;++i)DrawCircleLinesV(c,radius*i/4,Color{67,78,59,120});
            DrawLineV({c.x-radius,c.y},{c.x+radius,c.y},Color{67,78,59,120});
            DrawLineV({c.x,c.y-radius},{c.x,c.y+radius},Color{67,78,59,120});
            float angle=elapsed*100.f-90.f;
            DrawCircleSector(c,radius,angle-55,angle,36,Color{158,174,113,23});
            float rad=angle*DEG2RAD;
            DrawLineEx(c,{c.x+radius*std::cos(rad),c.y+radius*std::sin(rad)},1.5f*scale,Color{158,174,113,110});
            const Vector2 contacts[]={{-100,-35},{-70,80},{90,-55},{105,42},{-35,-102},{60,95}};
            for(auto p:contacts){
                float bearing=std::atan2(p.y,p.x)*RAD2DEG;
                float age=std::fmod(angle-bearing+720.f,360.f);
                Color col=rust;col.a=static_cast<unsigned char>(55+200*std::exp(-age/70.f));
                DrawRectangleRec(rect(1170+p.x-4,306+p.y-4,8,8),col);
            }
            center("HOSTILES DETECTED",1170,450,16,rust);
            DrawRectangleRec(rect(56,130,348,344),Color{25,31,27,255});
            DrawRectangleLinesEx(rect(56,130,348,344),scale,line);
            text("SYSTEM TERMINAL",76,148,18,olive);
            DrawRectangleRec(rect(76,180,308,1),line);
            const char* commands[]={"> zc-init --seal=OMEGA","> bio.sig --trace=E9","> uplink --rx-only","> ..."};
            const char* outputs[]={"[OK] VAULT 09 / LOCKED","[WARN] HOSTILE SIG: 0x7F","[OK] CHANNEL BLACK"};
            float time=std::max(0.f,elapsed-.25f);
            for(int i=0;i<4;++i){
                int len=int(std::strlen(commands[i]));
                float typing=len*.105f;
                int visible=std::clamp(int(time/.105f),0,len);
                std::string part(commands[i],visible);
                float y=198+i*62;
                text(part.c_str(),76,y,16,olive);
                if(time<typing+.28f||i==3){cursor(part,76,y,16,olive);break;}
                text(outputs[i],76,y+27,15,i==1?rust:muted);
                if(time<typing+.75f)break;
                time-=typing+.75f;
            }
            if(logo.id)DrawTexturePro(logo,{0,0,float(logo.width),float(logo.height)},rect(625,115,150,150),{},0,WHITE);
            center("ZomChess",700,275,72,ink);
            DrawRectangleRec(rect(455,388,490,3),olive);
            center("EVERY MOVE MATTERS",700,407,21,olive);
            text("THREAT LEVEL: CRITICAL",1050,48,17,rust);
        }else{
            DrawRectangleRec(rect(215,105,970,395),Color{25,31,27,255});
            DrawRectangleLinesEx(rect(215,105,970,395),scale,line);
            DrawRectangleRec(rect(215,105,970,4),olive);
            text("02 // RECOVERED PERSONAL LOG",250,132,20,olive);
            text("IF YOU FIND THIS...",250,177,40,ink);
            for(int i=0;i<=journalLine&&i<7;++i){
                auto full=localization::translate(journal[i],vi);
                std::string part=i<journalLine?full:full.substr(0,journalChar);
                text(part.c_str(),250,242+i*32,22,ink);
                if(i==journalLine)cursor(part,250,242+i*32,22,ink);
            }

        }
        center("Press any key or click to continue",700,530,18,ink);
        if(stage==0){DrawRectangleRec(rect(450,568,500,3),line);
        DrawRectangleRec(rect(450,568,500*std::clamp(elapsed/splashDuration,0.f,1.f),3),olive);}
        float fade=1.f-std::clamp(elapsed/.35f,0.f,1.f);
        DrawRectangle(0,0,int(W),int(H),Color{17,21,19,static_cast<unsigned char>(fade*255)});
        EndDrawing();
    }
};
}
#ifndef __EMSCRIPTEN__
void runSplashScreen(Font& gameFont){
    Intro intro;intro.init();
    while(!WindowShouldClose()){
        if(intro.tick(GetFrameTime()))break;
        intro.draw(gameFont);
    }
    intro.release();
}
#else
namespace { Intro intro; }
void RaylibApp::initWebSplash(){
    state.current_scene=GameScene::Splash;
    intro.init();
}
void RaylibApp::webSplash(float dtSeconds){
    if(intro.tick(dtSeconds)){
        intro.release();
        state.current_scene=GameScene::MainMenu;
        AudioManager::getInstance().playMusic("menu");
        return;
    }
    intro.draw(gameFont);
}
#endif
