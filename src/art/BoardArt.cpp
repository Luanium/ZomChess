#include "BoardArt.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace art {
namespace {
constexpr int Columns=32;
constexpr int BaseCount=static_cast<int>(Sprite::Count)*Frames;
constexpr int ActorCount=7*static_cast<int>(Facing::Count)*static_cast<int>(Pose::Count)*Frames;
constexpr int Count=BaseCount+ActorCount;
constexpr int Rows=(Count+Columns-1)/Columns;
constexpr int AtlasW=Columns*PixelSize,AtlasH=Rows*PixelSize;
int index(Sprite s,int f){return static_cast<int>(s)*Frames+(f%Frames+Frames)%Frames;}
int actorIndex(Sprite s,Facing dir,Pose pose,int frame){
    return BaseCount+(((static_cast<int>(s)*static_cast<int>(Facing::Count)+static_cast<int>(dir))*static_cast<int>(Pose::Count)+static_cast<int>(pose))*Frames+std::clamp(frame,0,Frames-1));
}
Color opacity(Color c,float a){c.a=static_cast<unsigned char>(std::clamp(a,0.0f,1.0f)*c.a);return c;}
int beat(double time,unsigned seed,double speed){return static_cast<int>(std::fmod(std::max(0.0,time)*speed+seed%11,3.0));}
}
BoardArt::~BoardArt(){release();}
bool BoardArt::init(const Style& s){
    std::vector<Color> data(AtlasW*AtlasH);
    for(int id=0;id<static_cast<int>(Sprite::Count);++id) for(int f=0;f<Frames;++f){
        Canvas c;s.paint(c,static_cast<Sprite>(id),f,s.palette);
        int n=index(static_cast<Sprite>(id),f),x0=(n%Columns)*PixelSize,y0=(n/Columns)*PixelSize;
        for(int y=0;y<PixelSize;++y)for(int x=0;x<PixelSize;++x)data[(y0+y)*AtlasW+x0+x]=c.pixels[y*PixelSize+x];
    }
    for(int id=0;id<7;++id)for(int d=0;d<static_cast<int>(Facing::Count);++d)
        for(int pose=0;pose<static_cast<int>(Pose::Count);++pose)for(int f=0;f<Frames;++f){
            Canvas c;
            auto sprite=static_cast<Sprite>(id);auto facing=static_cast<Facing>(d);auto action=static_cast<Pose>(pose);
            s.paintActor(c,sprite,facing,action,f,s.palette);
            int n=actorIndex(sprite,facing,action,f),x0=(n%Columns)*PixelSize,y0=(n/Columns)*PixelSize;
            for(int y=0;y<PixelSize;++y)for(int x=0;x<PixelSize;++x)data[(y0+y)*AtlasW+x0+x]=c.pixels[y*PixelSize+x];
        }
    Image im{data.data(),AtlasW,AtlasH,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    Texture2D next=LoadTextureFromImage(im);
    if(!next.id){TraceLog(LOG_WARNING,"BOARD ART: texture allocation failed");return false;}
    release();texture=next;current=&s;
    SetTextureFilter(texture,TEXTURE_FILTER_POINT);
    return true;
}
void BoardArt::release(){if(texture.id){if(IsWindowReady())UnloadTexture(texture);texture={};}}
void BoardArt::draw(Sprite s,Rectangle d,int f,Color tint,float rotation)const{
    if(!texture.id){
        const auto& p=palette();
        Color fill=p.gold;
        if(s==Sprite::Human)fill=p.human;
        else if(s<=Sprite::Corruptor)fill=p.zombie[static_cast<int>(s)-1];
        else if(s<=Sprite::Ice)fill=p.terrain[static_cast<int>(s)-static_cast<int>(Sprite::Dirt)];
        fill.a=tint.a;DrawRectangleRec(d,fill);return;
    }
    const int n=index(s,f);
    Rectangle src{float(n%Columns*PixelSize),float(n/Columns*PixelSize),float(PixelSize),float(PixelSize)};
    Vector2 origin{};
    if(rotation!=0){origin={d.width/2,d.height/2};d.x+=origin.x;d.y+=origin.y;}
    DrawTexturePro(texture,src,d,origin,rotation,tint);
}
void BoardArt::drawActor(Sprite s,Rectangle d,Facing dir,Pose pose,int frame,Color tint)const{
    if(!texture.id){draw(s,d,frame,tint);return;}
    const int n=actorIndex(s,dir,pose,frame);
    const Rectangle src{float(n%Columns*PixelSize),float(n/Columns*PixelSize),float(PixelSize),float(PixelSize)};
    DrawTexturePro(texture,src,d,{},0,tint);
}
void BoardArt::tile(Terrain t,Rectangle d,int x,int y,double time,const TerrainTransitionAnimation* trans)const{
    const unsigned seed=visualHash(x,y);
    auto frame=[&](Terrain v){return v==Terrain::Water||v==Terrain::Fire?beat(time,seed,current->motion.terrainFps):int(seed%Frames);};
    draw(terrain(t),d,frame(t));
    if(trans && trans->max_duration>0){
        float p=std::clamp(trans->timer/trans->max_duration,0.0f,1.0f);
        draw(terrain(trans->from_terrain),d,frame(trans->from_terrain),opacity(WHITE,1-p));
    }
}
void BoardArt::corners(Rectangle b,Color c,float l)const{
    const float r=b.x+b.width-2,bot=b.y+b.height-2;
    for(float x:{b.x,r})for(float y:{b.y,bot}){
        DrawRectangleRec({x==b.x?x:r-l+2,y,l,2},c);
        DrawRectangleRec({x,y==b.y?y:bot-l+2,2,l},c);
    }
}
void BoardArt::actor(Sprite s,Rectangle b,double time,unsigned seed,bool active,bool burning,bool frozen,bool paralyzed,ActorSample sample)const{
    const auto& p=palette();
    int f=sample.frame;
    if(sample.pose==Pose::Idle&&f==0&&!frozen&&!paralyzed) f=beat(time,seed,current->motion.idleFps);
    if(sample.pose==Pose::Idle&&(frozen||paralyzed))f=0;
    float dy=sample.pose==Pose::Idle&&!frozen&&!paralyzed&&f==1?-current->motion.idleLift:0.0f;
    DrawEllipse(int(b.x+b.width/2),int(b.y+b.height-3),b.width*.36f,3,Color{8,10,16,155});
    Rectangle dest{b.x+(b.width-32)/2+sample.dx,b.y+(b.height-32)/2+dy+sample.dy,32,32};
    if(active)corners(b,opacity(p.shock,.78f+.22f*std::sin(float(time)*12)),8);
    Color tint=frozen?Color{172,226,255,255}:WHITE;
    if(sample.hit>0){tint.g=static_cast<unsigned char>(tint.g*(1-.45f*sample.hit));tint.b=static_cast<unsigned char>(tint.b*(1-.45f*sample.hit));}
    drawActor(s,dest,sample.facing,sample.pose,f,tint);
    if(burning){
        for(int i=0;i<3;++i){float u=float(std::fmod(time*2.7+i*.37+seed%7*.1,1.0));int x=int(b.x+5+(visualHash(i,seed%101)%24));int y=int(b.y+b.height-3-u*26);DrawRectangle(x,y,3,4,opacity(p.flame,1-u));DrawRectangle(x+1,y+1,1,2,opacity(p.gold,1-u));}
    }
    if(frozen)corners(b,p.frost,6);
    if(paralyzed){
        float u=float(std::fmod(time*3.0+seed%5*.1,1.0));int x=int(b.x+3+u*(b.width-7));
        DrawLineEx({float(x),b.y+3},{float(x+3),b.y+8},2,p.shock);
        DrawLineEx({float(x+3),b.y+8},{float(x),b.y+12},2,p.shock);
    }
}
void BoardArt::item(Sprite s,Rectangle b,double time,unsigned seed,bool frozen)const{
    int f=frozen?0:beat(time,seed,current->motion.itemFps);float lift=s==Sprite::Mystery&&f==1?2:0;
    const float size=std::min(b.width,b.height);
    draw(s,{b.x+(b.width-size)/2,b.y+(b.height-size)/2-lift,size,size},f,frozen?Color{170,220,255,255}:WHITE);
}
void BoardArt::burst(Vector2 center,float progress,Color c,unsigned seed,float radius)const{
    const float t=std::clamp(progress,0.0f,1.0f);
    const float spread=radius*(.25f+.75f*t);
    for(int i=0;i<current->motion.burstParticles;++i){
        auto h=visualHash(i,seed%10007,19);float a=(h%360)*DEG2RAD;
        float r=spread*(.55f+float((h>>12)%45)/100);
        int x=int(center.x+std::cos(a)*r),y=int(center.y+std::sin(a)*r);
        int size=t<.3f?4:2;
        DrawRectangle(x,y,size,size,opacity(i%3==0?palette().highlight:c,1-t));
    }
}
} // namespace art
