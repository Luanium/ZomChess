#pragma once
#include "Types.h"
#include <algorithm>
#include <cmath>

namespace art {
enum class Facing : unsigned char { Down, Left, Right, Up, Count };
enum class Pose : unsigned char { Idle, Bite, Scratch, Knife, Grenade, Molotov, Shoot, Hit, Step, Count };
struct ActorSample {
    Facing facing=Facing::Down;
    Pose pose=Pose::Idle;
    int frame=0; // 0 wind-up, 1 contact/release, 2 recovery
    float dx=0,dy=0; // visual-only screen displacement
    float hit=0;
};
inline Facing facingFor(int dx,int dy,Facing fallback=Facing::Down){
    if(dx==0&&dy==0)return fallback;
    if(std::abs(dx)>=std::abs(dy))return dx<0?Facing::Left:Facing::Right;
    return dy<0?Facing::Up:Facing::Down;
}
inline Pose poseFor(FXType type){
    switch(type){
        case FXType::Bite:return Pose::Bite;
        case FXType::Scratch:return Pose::Scratch;
        case FXType::Knife:return Pose::Knife;
        case FXType::GrenadeFly:return Pose::Grenade;
        case FXType::Molotov:return Pose::Molotov;
        case FXType::Pistol:case FXType::Shotgun:case FXType::WarpBolt:return Pose::Shoot;
        default:return Pose::Idle;
    }
}
inline float elapsed(const VisualFX& fx){
    return fx.max_duration>0?std::clamp(1-fx.timer/fx.max_duration,0.0f,1.0f):1.0f;
}
inline bool isThrow(Pose p){return p==Pose::Grenade||p==Pose::Molotov;}
inline bool isMelee(Pose p){return p==Pose::Bite||p==Pose::Scratch||p==Pose::Knife;}
constexpr float ThrowRelease=.24f;
constexpr float ThrowLanding=.92f;
struct ThrowSample { float travel=0, height=0; bool airborne=false; };
inline ThrowSample throwSample(float t,float arcHeight){
    float u=std::clamp((t-ThrowRelease)/(ThrowLanding-ThrowRelease),0.f,1.f);
    return {u,4*arcHeight*u*(1-u),t>=ThrowRelease&&t<ThrowLanding};
}
inline ActorSample actionSample(const VisualFX& fx,Facing fallback,float lunge=12){
    ActorSample out;
    out.pose=poseFor(fx.type);
    const auto d=fx.visual_direction;
    out.facing=facingFor(d.x,d.y,fallback);
    const float t=elapsed(fx);
    const float contact=isThrow(out.pose)?ThrowRelease:.38f;
    out.frame=t<contact?0:t<.72f?1:2;
    const float length=std::hypot(float(d.x),float(d.y));
    if(length==0||out.pose==Pose::Idle)return out;
    // Exact 8-direction vector drives motion even though sprite art is cardinal.
    float distance=0;
    if(isMelee(out.pose)){
        if(t<.18f)distance=-3*t/.18f;
        else if(t<contact)distance=-3+(lunge+3)*(t-.18f)/(contact-.18f);
        else distance=lunge*std::max(0.f,1-(t-contact)/(1-contact));
    }else if(isThrow(out.pose)){
        distance=t<contact?-3*std::sin(t/contact*3.14159265f):4*std::sin((t-contact)/(1-contact)*3.14159265f);
    }else if(out.pose==Pose::Shoot)distance=-5*std::max(0.f,1-t*3);
    out.dx=distance*d.x/length;out.dy=distance*d.y/length;
    return out;
}
struct GridPoint { float x=0,y=0; };
struct ActorTrack {
    Position last{0,0};
    int hp=0;
    bool initialized=false;
    Facing facing=Facing::Down;
    double stepStart=-100,hitStart=-100;
    double stepDuration=.18;
    GridPoint stepFrom{};
    GridPoint externalFrom{};
    bool externalActive=false;
    unsigned bumpSerial=0;
    double bumpStart=-100;
    Position bumpDirection{0,0};

    float stepProgress(double now)const {
        return float(std::clamp((now-stepStart)/stepDuration,0.0,1.0));
    }
    bool walking(double now)const {return initialized&&stepProgress(now)<1;}
    GridPoint gridPosition(double now)const {
        // Full tile interpolation, not a small offset from the destination.
        // Smoothstep has zero speed at both ends; a new step can start from
        // the current rendered point without a discontinuity.
        const float t=stepProgress(now);
        const float ease=t*t*(3-2*t);
        return {stepFrom.x+(last.x-stepFrom.x)*ease,
                stepFrom.y+(last.y-stepFrom.y)*ease};
    }
    void update(Position pos,int health,double now,double duration=.18,bool externalMotion=false){
        if(!initialized){
            last=pos;stepFrom={float(pos.x),float(pos.y)};externalFrom=stepFrom;externalActive=externalMotion;hp=health;initialized=true;return;
        }
        if(externalMotion&&!externalActive)externalFrom=gridPosition(now);
        externalActive=externalMotion;
        if(pos!=last){
            int dx=pos.x-last.x,dy=pos.y-last.y;
            facing=facingFor(dx,dy,facing);
            const auto visible=gridPosition(now);
            if(!externalMotion&&std::abs(dx)<=1&&std::abs(dy)<=1){
                stepFrom=visible;stepStart=now;stepDuration=std::max(.01,duration);
            }else{
                stepFrom={float(pos.x),float(pos.y)};stepStart=-100;
            }
        }
        if(externalMotion){stepFrom={float(pos.x),float(pos.y)};stepStart=-100;}
        if(health<hp)hitStart=now;
        last=pos;hp=health;
    }
    void bump(unsigned serial,Position dir,double now){
        if(serial==bumpSerial)return;
        bumpSerial=serial;bumpDirection=dir;bumpStart=now;
        facing=facingFor(dir.x,dir.y,facing);
    }
    ActorSample sample(double now,const VisualFX* cue,float lunge=12,const VisualFX* impact=nullptr,bool animateStep=true){
        ActorSample out;
        out.facing=facing;
        if(animateStep&&walking(now)){
            const float t=stepProgress(now);
            out.pose=Pose::Step;out.frame=t<.30f?0:t<.67f?1:2;
        }
        const double bumpAge=now-bumpStart;
        if(animateStep&&!walking(now)&&bumpAge>=0&&bumpAge<.18){
            const float n=std::hypot(float(bumpDirection.x),float(bumpDirection.y));
            if(n>0){
                const float amount=5*std::sin(float(bumpAge/.18)*3.14159265f);
                out.dx=amount*bumpDirection.x/n;out.dy=amount*bumpDirection.y/n;
                out.pose=Pose::Step;out.frame=1;
            }
        }
        if(cue&&poseFor(cue->type)!=Pose::Idle){out=actionSample(*cue,facing,lunge);facing=out.facing;}
        // Damage is applied by gameplay immediately. Delay only the visual flinch
        // to the contact frame of a confirmed melee strike.
        if(impact&&impact->visual_damage>0){
            hitStart=-100;
            const float t=elapsed(*impact);
            if(t>=.38f&&t<.85f){
                const float age=(t-.38f)/.47f;
                out.hit=1-age;
                if(out.pose==Pose::Idle||out.pose==Pose::Step){
                    out.pose=Pose::Hit;out.frame=std::min(2,int(age*3));
                    const auto d=impact->visual_direction;
                    out.facing=facingFor(-d.x,-d.y,out.facing);
                    const float n=std::hypot(float(d.x),float(d.y));
                    if(n>0){out.dx=3*d.x/n*(1-age);out.dy=3*d.y/n*(1-age);}
                }
            }
        }else{
            const float hitAge=float(now-hitStart);
            if(hitAge>=0&&hitAge<.22f){
                out.hit=1-hitAge/.22f;
                if(out.pose==Pose::Idle||out.pose==Pose::Step){
                    out.pose=Pose::Hit;out.frame=hitAge<.08f?0:hitAge<.15f?1:2;
                }
            }
        }
        return out;
    }
};
} // namespace art
