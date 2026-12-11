#include "BoardArt.h"
#include <algorithm>
#include <cmath>

namespace art {
void Canvas::dot(int x,int y,Color c) {
    if(x>=0 && x<PixelSize && y>=0 && y<PixelSize) pixels[y*PixelSize+x]=c;
}
void Canvas::rect(int x,int y,int w,int h,Color c) {
    for(int yy=y;yy<y+h;++yy) for(int xx=x;xx<x+w;++xx) dot(xx,yy,c);
}
void Canvas::line(int x,int y,int x2,int y2,Color c) {
    int dx=std::abs(x2-x),sx=x<x2?1:-1,dy=-std::abs(y2-y),sy=y<y2?1:-1,err=dx+dy;
    for(;;) { dot(x,y,c); if(x==x2&&y==y2)break; int e=2*err; if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;} }
}
std::uint32_t visualHash(int x,int y,unsigned salt) {
    auto h=static_cast<std::uint32_t>(x)*0x9e3779b9u ^ static_cast<std::uint32_t>(y)*0x85ebca6bu ^ salt*0xc2b2ae35u;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;return h^(h>>16);
}
namespace {
constexpr Color rgb(unsigned v) { return {static_cast<unsigned char>(v>>16),static_cast<unsigned char>(v>>8),static_cast<unsigned char>(v),255}; }
Color shade(Color c,int delta) {
    auto f=[delta](int v){return static_cast<unsigned char>(std::clamp(v+delta,0,255));};
    return {f(c.r),f(c.g),f(c.b),c.a};
}
void outlined(Canvas& c,int x,int y,int w,int h,Color fill,const Palette& p) {
    c.rect(x,y,w,h,p.ink);c.rect(x+1,y+1,w-2,h-2,fill);
}
void person(Canvas& c,Sprite s,int frame,const Palette& p) {
    const bool human=s==Sprite::Human;
    const auto index=human?0:static_cast<int>(s)-static_cast<int>(Sprite::Clever);
    const Color coat=human?p.human:p.zombie[index];
    const Color face=human?p.skin:shade(coat,35);
    const Color dark=shade(coat,-45), light=shade(coat,35);
    const int stride=frame==1?1:frame==2?-1:0;
    // Boots and trousers: staggered legs give every actor a 3-frame walk cycle.
    outlined(c,4,10+stride,4,5-stride,dark,p);
    outlined(c,8,10-stride,4,5+stride,dark,p);
    c.rect(4,14,4,1,p.ink);c.rect(9,14,4,1,p.ink);
    // Torso, shoulder silhouette, hands.
    outlined(c,3,6,10,6,coat,p);
    c.rect(5,7,5,1,light);c.rect(5,10,6,1,dark);
    outlined(c,1,7+stride,4,5,face,p);
    outlined(c,11,7-stride,4,5,face,p);
    // Head: eyes, nose, jaw, hair/helmet. Faces remain readable at 2x.
    outlined(c,4,1,8,7,face,p);
    c.rect(5,2,6,2,human?p.human:dark);
    c.dot(6,4,human?p.ink:p.highlight);c.dot(9,4,human?p.ink:p.highlight);
    c.rect(7,6,3,1,human?shade(p.skin,-45):p.ink);
    if(human) {
        c.rect(3,1,10,3,p.ink);c.rect(4,1,8,2,p.metal);
        c.rect(4,3,9,1,p.highlight);c.rect(5,7,6,3,dark);
        c.rect(5,7,2,3,light);c.rect(9,7,2,3,light);
        c.rect(7,9,2,1,p.gold);
        c.line(11,10,15,6,p.ink);c.line(12,9,15,6,p.metal);c.dot(15,6,p.highlight);
    } else if(s==Sprite::Clever) {
        c.rect(5,2,6,1,p.metal);c.rect(5,4,6,1,p.ink);
        c.dot(6,4,p.highlight);c.dot(9,4,p.highlight);
        c.line(5,7,10,11,p.gold);
    } else if(s==Sprite::Fast) {
        c.rect(3,2,10,2,p.ink);c.rect(4,2,8,1,light);
        c.line(2,7,0,5,p.highlight);c.line(13,7,15,5,p.highlight);
        c.rect(5,9,5,1,p.highlight);
    } else if(s==Sprite::Exploder) {
        outlined(c,3,6,10,7,p.flame,p);c.rect(5,8,6,3,dark);
        c.rect(6,8,4,1,p.highlight);c.dot(8,10,frame==1?p.highlight:p.blood);
        c.rect(4,11,8,1,p.gold);
    } else if(s==Sprite::Vampire) {
        c.line(3,6,1,13,p.ink);c.line(12,6,14,13,p.ink);
        c.rect(2,9,2,4,dark);c.rect(12,9,2,4,dark);
        c.rect(5,2,6,1,p.ink);c.dot(6,6,p.highlight);c.dot(10,6,p.highlight);
        c.rect(7,7,2,3,p.blood);
    } else if(s==Sprite::Sick) {
        c.rect(5,5,6,2,p.highlight);c.dot(6,5,p.ink);c.dot(9,5,p.ink);
        c.rect(5,8,6,3,dark);c.dot(6,8,p.gold);c.dot(9,10,p.gold);
        c.dot(1,5,light);c.dot(14,3+frame,light);
    } else if(s==Sprite::Corruptor) {
        c.line(4,3,2,0,p.ink);c.line(11,3,13,0,p.ink);
        c.line(4,3,2,1,p.accent);c.line(11,3,13,1,p.accent);
        c.line(5,7,8,10,p.highlight);c.line(10,7,8,10,p.highlight);
        c.dot(8,10,p.accent);c.dot(2,12,p.accent);c.dot(13,12,p.accent);
    }
}
// Directional anatomy stays upright: side views are profiles, up shows the
// back of the helmet/head. Pose frames redraw limbs, not rotate the whole body.
void paintActor(Canvas& c,Sprite s,Facing dir,Pose pose,int f,const Palette& p) {
    const bool human=s==Sprite::Human;
    const Color coat=human?p.human:p.zombie[static_cast<int>(s)-1];
    const Color face=human?p.skin:shade(coat,35);
    const Color dark=shade(coat,-45), light=shade(coat,35);
    const bool side=dir==Facing::Left||dir==Facing::Right;
    const bool back=dir==Facing::Up;
    // Construct right-facing profile, mirror at the end for left.
    const bool strike=f==1 && isMelee(pose);
    const bool throwing=isThrow(pose);
    const int lean=strike?(side?1:0):0;
    const int stride=pose==Pose::Step?(f==1?1:f==2?-1:0):strike?1:0;
    const int headX=(side?6:4)+lean;
    const int headY=strike&&!side&&!back?3:((pose==Pose::Bite&&f==0)||(pose==Pose::Hit&&f==0)?0:1);
    auto limb=[&](int x,int y,int x2,int y2,Color col){
        c.line(x,y,x2,y2,p.ink);c.line(x,y+1,x2,y2+1,p.ink);
        c.line(x,y,x2,y2,col);
        c.dot(x2,y2,face);
    };
    outlined(c,side?4:3,7,side?8:10,6,coat,p);
    outlined(c,4,11+stride,4,4-stride,dark,p);
    outlined(c,8,11-stride,4,4+stride,dark,p);
    c.rect(4,14,4,1,p.ink);c.rect(9,14,4,1,p.ink);
    c.rect(side?5:4,8,side?6:8,1,light);
    if(back){c.rect(5,7,6,5,dark);c.rect(6,8,4,3,human?p.metal:light);}
    if(s==Sprite::Exploder){c.rect(5,7,6,5,p.flame);c.rect(6,8,4,3,dark);c.dot(8,9,p.gold);}
    if(s==Sprite::Vampire){c.line(3,8,1,13,p.ink);c.line(12,8,14,13,p.ink);c.rect(5,8,2,4,p.blood);}
    if(s==Sprite::Sick){c.dot(5,9,p.gold);c.dot(9,11,p.gold);}
    if(s==Sprite::Corruptor){c.line(5,8,8,11,p.accent);c.line(10,8,8,11,p.highlight);}
    if(s==Sprite::Clever)c.line(5,8,10,12,p.gold);
    if(s==Sprite::Fast)c.rect(5,9,5,1,p.highlight);
    // Far arm behind face/near arm. Wind-up draws back, contact extends.
    int ax=side?10:12,ay=8,ex=side?12:13,ey=11;
    int bx=side?5:3,by=8,bex=side?3:2,bey=11;
    if(pose==Pose::Hit){ex=f==2?12:side?14:15;ey=f==2?10:f==1?5:7;bex=f==2?3:1;bey=f==2?10:6;}
    if(pose==Pose::Bite){
        if(strike){ex=side?15:11;ey=back?3:8;bex=side?13:4;bey=back?3:8;}
        else if(f==0){ex=side?8:13;ey=5;bex=side?3:1;bey=7;}
    }
    if(pose==Pose::Scratch){
        ex=f==0?(side?5:14):f==1?(side?15:12):12;
        ey=f==0?3:f==1?(back?1:10):12;
        bex=side?3:2;bey=10;
    }
    if(pose==Pose::Knife||pose==Pose::Shoot){
        ex=f==0?(side?8:12):f==1?(side?13:8):12;
        ey=back?(f==1?4:5):(f==1?(side?7:11):9);
    }
    if(throwing){
        ex=f==0?(side?4:12):f==1?(side?14:9):12;
        ey=f==0?2:f==1?(back?1:side?5:12):10;
    }
    limb(bx,by,bex,bey,dark);
    if(back)limb(ax,ay,ex,ey,coat);
    outlined(c,headX,headY,side?7:8,7,back?dark:face,p);
    c.rect(headX+1,headY+1,side?5:6,2,human?p.metal:dark);
    if(human){c.rect(headX-1,headY,side?8:10,3,p.ink);c.rect(headX,headY,side?6:8,2,p.metal);}
    if(back){c.rect(headX+1,headY+3,side?5:6,2,human?p.metal:dark);c.dot(headX+3,headY+5,light);}
    else if(side){
        c.dot(headX+4,headY+3,human?p.ink:p.highlight);
        c.dot(headX+6,headY+4,face);
        c.rect(headX+4,headY+5,strike&&pose==Pose::Bite?3:2,1,p.ink);
        if(strike&&pose==Pose::Bite){c.dot(headX+5,headY+5,p.highlight);c.dot(headX+6,headY+6,p.blood);}
    }else{
        c.dot(headX+2,headY+3,human?p.ink:p.highlight);
        c.dot(headX+5,headY+3,human?p.ink:p.highlight);
        c.rect(headX+2,headY+5,4,strike&&pose==Pose::Bite?2:1,p.ink);
        if(strike&&pose==Pose::Bite){c.dot(headX+2,headY+5,p.highlight);c.dot(headX+5,headY+5,p.highlight);}
    }
    if(s==Sprite::Corruptor){c.line(headX,headY+2,headX-2,0,p.accent);c.line(headX+6,headY+2,headX+8,0,p.accent);}
    if(s==Sprite::Fast)c.rect(headX,headY+1,side?7:8,1,light);
    if(s==Sprite::Vampire&&!back){c.dot(headX+2,headY+5,p.highlight);c.dot(headX+4,headY+5,p.highlight);}
    if(s==Sprite::Sick&&!back){c.rect(headX+1,headY+5,side?4:6,1,p.highlight);}
    if(!back)limb(ax,ay,ex,ey,coat);
    if(pose==Pose::Knife||pose==Pose::Shoot){
        int vx=side?1:0,vy=side?0:back?-1:1;
        if(f==0&&!back){vx=side?0:1;vy=-1;}
        int len=pose==Pose::Knife?4:3;
        c.line(ex,ey,ex+vx*len,ey+vy*len,p.ink);
        c.line(ex+vx,ey+vy,ex+vx*len,ey+vy*len,p.metal);
        if(pose==Pose::Knife)c.dot(ex+vx*len,ey+vy*len,p.highlight);
        else {
            // Wider barrel and a square muzzle distinguish ranged poses.
            c.line(ex-vy,ey+vx,ex+vx*len-vy,ey+vy*len+vx,p.ink);
            c.dot(ex+vx*len-vy,ey+vy*len+vx,p.highlight);
        }
    }
    if(pose==Pose::Scratch&&strike){for(int i=0;i<3;++i)c.dot(ex+(side?1: i-1),ey+(side?i-1:back?-1:1),p.highlight);}
    if(throwing&&f==0){
        c.rect(ex-1,ey-2,3,3,p.ink);c.dot(ex,ey-1,pose==Pose::Grenade?p.zombie[0]:p.flame);c.dot(ex,ey-3,p.gold);
    }
    if(pose==Pose::Idle&&f==1)c.dot(side?6:5,9,light);
    if(pose==Pose::Idle&&f==2)c.dot(side?7:6,10,dark);
    if(dir==Facing::Left)for(int y=0;y<PixelSize;++y)for(int x=0;x<PixelSize/2;++x)
        std::swap(c.pixels[y*PixelSize+x],c.pixels[y*PixelSize+PixelSize-1-x]);
}
void tile(Canvas& c,Sprite s,int f,const Palette& p) {
    const int idx=static_cast<int>(s)-static_cast<int>(Sprite::Dirt);
    const Color base=p.terrain[idx],lo=shade(base,-20),hi=shade(base,22);
    c.rect(0,0,16,16,base);
    c.rect(0,15,16,1,shade(base,-28));c.rect(15,0,1,16,lo);
    if(s==Sprite::Dirt) {
        for(int i=0;i<15;++i){auto h=visualHash(i,f,9);int x=h%14,y=(h>>8)%14;c.rect(x,y,1+(i%3==0),1,i%3?lo:hi);}
        c.line(2,12,5,11,lo);
    } else if(s==Sprite::Wall) {
        for(int y=0;y<16;y+=5){c.rect(0,y,16,1,lo);for(int x=-(y%2)*4;x<16;x+=8){c.rect(x,y,1,5,lo);c.rect(x+1,y+1,6,1,hi);}}
        c.rect(0,0,16,2,hi);c.rect(0,13,16,3,shade(base,-35));
    } else if(s==Sprite::Water) {
        for(int y=2;y<15;y+=4){int x=(y*3+f*3)%11;c.rect(x,y,5,1,hi);c.rect((x+7)%13,y+1,3,1,lo);}
    } else if(s==Sprite::Forest) {
        for(int i=0;i<3;++i){int x=1+(i*5+f)%12,y=2+(i*7+f)%9;
            c.rect(x+1,y+5,2,3,shade(p.terrain[0],-12));c.rect(x,y+2,5,4,lo);
            c.rect(x+1,y,3,5,hi);c.rect(x+2,y,1,2,shade(base,42));}
    } else if(s==Sprite::Ice) {
        c.line(0,9,5,4,hi);c.line(5,4,10,6,hi);c.line(10,6,15,1,hi);
        c.line(5,4,6,0,lo);c.line(10,6,8,15,lo);c.line(8,11,2,14,lo);c.rect(2+f,2,3,1,p.highlight);
    } else {
        for(int i=0;i<4;++i){int x=1+i*4;int h=4+(i+f)%3*2;
            c.rect(x,14-h,3,h,p.flame);c.rect(x+1,13-h/2,1,h/2,p.gold);c.dot(x+1,10-h,p.highlight);}
        c.rect(1,13,13,2,shade(base,-28));
    }
}
void icon(Canvas& c,Sprite s,int f,const Palette& p) {
    const auto ink=p.ink, gold=p.gold, metal=p.metal, hi=p.highlight;
    switch(s) {
    case Sprite::Mystery:
        outlined(c,2,5,12,9,shade(gold,-55),p);c.rect(3,5,10,3,gold);c.rect(3,9,10,1,ink);
        c.rect(4,6,2,7,metal);c.rect(10,6,2,7,metal);c.rect(7,9,2,2,hi);
        c.dot(7,2+f%2,hi);c.dot(6,3+f%2,gold);c.dot(8,3+f%2,gold);break;
    case Sprite::Grenade:
        outlined(c,4,5,8,9,p.zombie[0],p);c.rect(5,7,6,1,metal);c.rect(5,10,6,1,ink);
        outlined(c,6,2,5,4,metal,p);c.rect(10,1,3,1,hi);c.dot(8,3,f==1?p.blood:gold);break;
    case Sprite::Mine:
        outlined(c,1,7,14,6,metal,p);c.rect(3,6,10,2,ink);c.rect(4,6,8,1,p.zombie[0]);
        c.rect(3,9,2,2,hi);c.rect(11,9,2,2,hi);c.rect(7,5,2,3,f==1?p.blood:gold);break;
    case Sprite::Molotov:
        outlined(c,5,5,7,10,p.zombie[0],p);c.rect(6,8,5,4,p.flame);c.rect(6,3,3,3,metal);
        c.line(8,3,10,1,gold);c.rect(10,0+f%2,2,3,p.flame);c.dot(10,1+f%2,hi);break;
    case Sprite::Warp:
        c.line(1,8,7,2,ink);c.line(7,2,14,8,ink);c.line(14,8,7,14,ink);c.line(7,14,1,8,ink);
        c.line(3,8,7,4,p.zombie[3]);c.line(7,4,12,8,p.zombie[3]);c.line(12,8,7,12,p.accent);c.line(7,12,3,8,p.accent);
        c.rect(6,6,3,4,hi);c.dot(7,5,gold);break;
    case Sprite::Pistol:
        outlined(c,2,4,12,5,metal,p);c.rect(3,5,9,1,hi);outlined(c,4,8,5,6,shade(metal,-35),p);
        c.rect(6,9,4,3,ink);c.dot(9,10,metal);break;
    case Sprite::Shotgun:
        c.line(1,13,14,2,ink);c.line(1,12,13,2,metal);c.line(3,12,14,3,hi);
        c.line(2,13,7,8,gold);c.line(3,14,7,10,shade(gold,-45));c.line(7,8,10,7,p.flame);break;
    case Sprite::Knife: case Sprite::IcePick:
        c.line(3,12,11,3,ink);c.line(4,12,12,4,metal);c.line(5,10,12,3,hi);
        c.rect(2,11,4,3,shade(gold,-30));c.line(3,9,7,13,ink);
        if(s==Sprite::IcePick){c.line(8,2,14,5,ink);c.line(8,3,14,6,p.frost);}break;
    case Sprite::Move:
        outlined(c,3,2,5,7,metal,p);outlined(c,8,7,5,7,metal,p);c.rect(4,7,3,1,hi);c.rect(9,12,3,1,hi);break;
    case Sprite::Health: case Sprite::Stamina:
        outlined(c,4,5,8,9,s==Sprite::Health?p.blood:p.accent,p);c.rect(6,2,4,3,metal);c.rect(6,7,1,4,hi);
        c.rect(7,9,4,1,hi);if(s==Sprite::Health)c.rect(8,8,1,3,hi);break;
    case Sprite::PistolAmmo: case Sprite::ShotgunAmmo:
        for(int i=0;i<3;++i){int x=2+i*4;outlined(c,x,4,4,10,s==Sprite::PistolAmmo?gold:p.blood,p);c.rect(x+1,2,2,3,metal);c.rect(x+1,12,2,1,hi);}break;
    case Sprite::Bait:
        c.rect(1,6,12,7,ink);c.rect(3,4,9,10,ink);c.rect(3,6,8,6,p.blood);
        c.rect(4,5,6,2,p.skin);c.rect(3,8,2,3,p.skin);c.rect(7,8,3,2,p.skin);
        c.rect(11,8,3,2,hi);c.rect(13,7,2,4,hi);break;
    case Sprite::Airstrike:
        outlined(c,3,5,10,10,metal,p);c.rect(4,6,8,4,ink);c.rect(5,7,6,2,p.accent);
        c.rect(5,11,6,1,hi);c.rect(5,13,2,1,ink);c.rect(9,13,2,1,ink);
        c.rect(4,1,2,5,metal);c.line(8,3,10,1,hi);c.line(10,4,14,2,hi);break;
    case Sprite::Reflex:
        c.line(2,13,12,3,ink);c.line(3,12,13,2,hi);c.line(4,12,13,3,metal);
        c.rect(2,11,4,4,gold);c.line(2,9,7,14,ink);
        c.line(1,1,5,1,gold);c.line(5,1,3,5,gold);c.line(3,5,7,5,gold);c.line(7,5,2,9,gold);break;
    case Sprite::Burned:
        c.rect(4,8,8,6,p.blood);c.rect(6,4,5,9,p.flame);c.rect(8,1,2,6,p.flame);
        c.rect(3,6,3,6,p.flame);c.rect(6,9,4,5,gold);c.rect(7,11,2,3,hi);break;
    case Sprite::Frozen:
        c.line(8,1,8,14,p.frost);c.line(2,4,14,11,p.frost);c.line(2,11,14,4,p.frost);
        c.line(5,2,8,5,hi);c.line(11,2,8,5,hi);c.line(5,13,8,10,hi);c.line(11,13,8,10,hi);c.rect(7,7,3,3,hi);break;
    case Sprite::Paralyzed:
        c.rect(6,1,6,3,gold);c.rect(4,4,6,4,gold);c.rect(7,7,6,3,gold);c.rect(6,10,4,3,gold);c.rect(5,13,2,2,gold);break;
    case Sprite::WeatherClear: case Sprite::WeatherHeat:
        c.rect(5,5,6,6,gold);c.rect(6,4,4,8,gold);c.rect(4,6,8,4,gold);
        c.rect(7,1,2,2,gold);c.rect(7,13,2,2,gold);c.rect(1,7,2,2,gold);c.rect(13,7,2,2,gold);
        c.dot(3,3,gold);c.dot(12,3,gold);c.dot(3,12,gold);c.dot(12,12,gold);
        if(s==Sprite::WeatherHeat){c.rect(6,5,4,6,p.flame);c.line(1,14,4,12,p.flame);c.line(11,14,14,12,p.flame);}break;
    case Sprite::WeatherWind:
        c.line(1,4,11,4,hi);c.line(11,4,13,2,hi);c.line(13,2,11,1,hi);
        c.line(1,8,14,8,p.frost);c.line(2,12,10,12,hi);c.line(10,12,12,14,hi);c.line(12,14,14,13,hi);break;
    case Sprite::WeatherRain: case Sprite::WeatherCloud: case Sprite::WeatherLightning: case Sprite::WeatherSnow:
        {Color cloud=s==Sprite::WeatherCloud?shade(metal,-45):metal;
        c.rect(2,5,12,5,ink);c.rect(4,2,7,7,ink);c.rect(3,5,10,4,cloud);c.rect(5,3,5,4,cloud);c.rect(5,3,4,1,hi);
        if(s==Sprite::WeatherRain){for(int x:{4,8,12})c.line(x,11,x-2,14,p.frost);}
        if(s==Sprite::WeatherLightning){c.rect(8,9,3,2,gold);c.rect(6,11,5,2,gold);c.line(8,12,5,15,gold);}
        if(s==Sprite::WeatherSnow){for(int x:{3,8,13}){c.line(x-1,12,x+1,12,hi);c.line(x,11,x,13,hi);}}
        }break;
    case Sprite::WeatherUnknown:
        c.rect(5,2,6,2,metal);c.rect(10,4,2,3,metal);c.rect(7,7,4,2,metal);c.rect(7,9,2,2,metal);c.rect(7,13,2,2,hi);break;
    case Sprite::Junk:
        // Worn sock: cuff, bent ankle, rounded toe and patched heel.
        c.rect(3,1,7,9,ink);c.rect(4,8,10,5,ink);c.rect(6,12,7,2,ink);
        c.rect(4,2,5,8,metal);c.rect(5,9,8,3,metal);c.rect(6,12,6,1,metal);
        c.rect(4,2,5,2,hi);c.rect(4,4,5,1,shade(metal,-35));
        c.rect(5,9,3,3,shade(metal,-40));c.rect(11,10,2,2,hi);
        c.dot(6,6,ink);c.dot(7,7,ink);break;
    default:break;
    }
}
void paint(Canvas& c,Sprite s,int frame,const Palette& p) {
    if(s<=Sprite::Corruptor) person(c,s,frame,p);
    else if(s<=Sprite::Ice) tile(c,s,frame,p);
    else icon(c,s,frame,p);
}
const Style wasteland{
    "wasteland",
    {rgb(0x151923),rgb(0xf4e8cf),rgb(0x8394a3),rgb(0xe0ad83),rgb(0x477687),rgb(0x65d9ce),
     {rgb(0x70984c),rgb(0x4ca3e1),rgb(0xd67a36),rgb(0xa566bf),rgb(0xb4a94c),rgb(0x31a99e)},
     {rgb(0x534038),rgb(0x244c66),rgb(0x4b515d),rgb(0x6a2c25),rgb(0x31543d),rgb(0x79a9ba)},
     rgb(0xe7bd67),rgb(0xf07836),rgb(0xbce9ff),rgb(0xffe26b),rgb(0xe05252)},
    paint, paintActor
};
const Style contrast{
    "contrast",
    {rgb(0x101018),rgb(0xffffff),rgb(0x9cacc6),rgb(0xffd0a1),rgb(0x186ed1),rgb(0x14eacb),
     {rgb(0x69c447),rgb(0x35bbff),rgb(0xff8a26),rgb(0xd67aff),rgb(0xf6d34a),rgb(0x00c5b5)},
     {rgb(0x67472d),rgb(0x205d91),rgb(0x5d6576),rgb(0x8c3626),rgb(0x307343),rgb(0x92cee7)},
     rgb(0xffdf70),rgb(0xff7c21),rgb(0xc9f9ff),rgb(0xffff6d),rgb(0xff4b66)},
    paint, paintActor
};
}
namespace {
constexpr std::array<const Style*,2> styles{&wasteland,&contrast};
}
const Style& style(std::string_view name) {
    for(const auto* candidate:styles) if(candidate->name==name)return *candidate;
    return contrast;
}
const Style& nextStyle(std::string_view name) {
    for(size_t i=0;i<styles.size();++i)
        if(styles[i]->name==name)return *styles[(i+1)%styles.size()];
    return *styles.front();
}
Sprite zombie(ZombieType t) {
    switch(t){case ZombieType::Fast:return Sprite::Fast;case ZombieType::Exploding:return Sprite::Exploder;case ZombieType::Vampire:return Sprite::Vampire;case ZombieType::Sick:return Sprite::Sick;case ZombieType::Corruptor:return Sprite::Corruptor;default:return Sprite::Clever;}
}
Sprite terrain(Terrain t) {
    switch(t){case Terrain::Water:return Sprite::Water;case Terrain::Wall:return Sprite::Wall;case Terrain::Fire:return Sprite::Fire;case Terrain::Forest:return Sprite::Forest;case Terrain::Ice:return Sprite::Ice;default:return Sprite::Dirt;}
}
Sprite loot(LootType t) {
    switch(t){case LootType::Bait:return Sprite::Bait;case LootType::HealthPotion:return Sprite::Health;case LootType::StaminaPotion:return Sprite::Stamina;case LootType::PistolAmmo:return Sprite::PistolAmmo;case LootType::ShotgunAmmo:return Sprite::ShotgunAmmo;case LootType::WarpBolt:return Sprite::Warp;case LootType::Grenade:return Sprite::Grenade;case LootType::Molotov:return Sprite::Molotov;case LootType::Mine:return Sprite::Mine;default:return Sprite::Junk;}
}
} // namespace art
