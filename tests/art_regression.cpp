#include "art/BoardArt.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <set>
#include <stdexcept>
#include <cstdint>

namespace {
void require(bool v,const char* why){if(!v)throw std::runtime_error(why);}
std::uint64_t digest(const art::Canvas& c){
    std::uint64_t hash=14695981039346656037ull;
    for(Color p:c.pixels)for(auto byte:{p.r,p.g,p.b,p.a}){hash^=byte;hash*=1099511628211ull;}
    return hash;
}
}
int main(){
    using namespace art;
    try{
        constexpr int count=static_cast<int>(Sprite::Count);
        std::array<std::uint64_t,count*Frames> previous{};
        int validated=0;
        for(const auto name:{"wasteland","contrast"}){
            const auto& selected=style(name);
            std::set<std::uint64_t> uniqueActors;
            for(int id=0;id<count;++id){
                const auto sprite=static_cast<Sprite>(id);
                std::set<std::uint64_t> variations;
                for(int f=0;f<Frames;++f){
                    Canvas a,b;selected.paint(a,sprite,f,selected.palette);selected.paint(b,sprite,f,selected.palette);
                    require(digest(a)==digest(b),"non-deterministic sprite");
                    const int opaque=std::count_if(a.pixels.begin(),a.pixels.end(),[](Color c){return c.a!=0;});
                    require(opaque>8,"empty sprite");
                    if(sprite>=Sprite::Dirt&&sprite<=Sprite::Ice)require(opaque==PixelSize*PixelSize,"transparent terrain");
                    else require(opaque<PixelSize*PixelSize,"actor/item has opaque backdrop");
                    if(sprite<=Sprite::Corruptor&&f==0)uniqueActors.insert(digest(a));
                    variations.insert(digest(a));
                    const int i=id*Frames+f;
                    if(selected.name=="contrast")require(digest(a)!=previous[i],"contrast palette did not change sprite");
                    else previous[i]=digest(a);
                    ++validated;
                }
                if(sprite<=Sprite::Corruptor||sprite==Sprite::Water||sprite==Sprite::Fire)
                    require(variations.size()>1,"animated sprite has no variation");
            }
            require(uniqueActors.size()==7,"actor identities indistinguishable");
        }
        int actorFrames=0;
        for(const auto name:{"wasteland","contrast"}){
            const auto& selected=style(name);
            for(int id=0;id<7;++id){
                const auto sprite=static_cast<Sprite>(id);
                std::set<std::uint64_t> directions;
                for(int d=0;d<int(Facing::Count);++d){
                    const auto facing=static_cast<Facing>(d);
                    std::set<std::uint64_t> contacts;
                    for(int pose=0;pose<int(Pose::Count);++pose){
                        std::set<std::uint64_t> variants;
                        for(int f=0;f<Frames;++f){
                            Canvas a,b;
                            selected.paintActor(a,sprite,facing,static_cast<Pose>(pose),f,selected.palette);
                            selected.paintActor(b,sprite,facing,static_cast<Pose>(pose),f,selected.palette);
                            require(digest(a)==digest(b),"actor pose not deterministic");
                            const int opaque=std::count_if(a.pixels.begin(),a.pixels.end(),[](Color c){return c.a!=0;});
                            require(opaque>8&&opaque<PixelSize*PixelSize,"actor pose transparency");
                            variants.insert(digest(a));
                            if(f==1)contacts.insert(digest(a));
                            if(pose==int(Pose::Idle)&&f==0)directions.insert(digest(a));
                            ++actorFrames;
                        }
                        require(variants.size()>1,"action pose frames indistinguishable");
                    }
                    require(contacts.size()>=7,"too many identical action contacts");
                }
                require(directions.size()==4,"facing sprites indistinguishable");
            }
        }
        require(facingFor(0,-1)==Facing::Up&&facingFor(0,1)==Facing::Down&&facingFor(-1,0)==Facing::Left&&facingFor(1,0)==Facing::Right,"cardinal facing");
        VisualFX fx;fx.type=FXType::Scratch;fx.max_duration=fx.timer=1;fx.visual_direction={-1,1};
        fx.timer=.62f;auto contact=actionSample(fx,Facing::Down);
        require(contact.pose==Pose::Scratch&&contact.facing==Facing::Left&&contact.dx<0&&contact.dy>0&&std::abs(std::hypot(contact.dx,contact.dy)-12)<.001f,"diagonal strike");
        fx.timer=0;auto end=actionSample(fx,Facing::Down);
        require(std::hypot(end.dx,end.dy)<.001f,"strike recovers to cell");
        auto flight=throwSample((ThrowRelease+ThrowLanding)/2,32);
        require(!throwSample(.1f,32).airborne&&flight.airborne&&std::abs(flight.height-32)<.001f&&!throwSample(1,32).airborne,"parabolic throw");
        ActorTrack track;track.update({3,3},5,0);track.update({4,3},5,1);
        auto step=track.sample(1.05,nullptr);
        require(step.pose==Pose::Step&&step.facing==Facing::Right,"directional step");
        require(std::abs(track.gridPosition(1).x-3)<.001f,"step begins at the old tile");
        require(track.gridPosition(1.09).x>3.49f&&track.gridPosition(1.09).x<3.51f,"full tile midpoint");
        require(std::abs(track.gridPosition(1.18).x-4)<.001f,"step ends at new tile");
        ActorTrack rapid;rapid.update({3,3},5,0);rapid.update({4,3},5,1,.24);
        auto before=rapid.gridPosition(1.08);rapid.update({4,4},5,1.08,.24);
        auto after=rapid.gridPosition(1.08);
        require(std::hypot(before.x-after.x,before.y-after.y)<.001f,"rapid move is continuous");
        require(std::hypot(rapid.gridPosition(1.32).x-4,rapid.gridPosition(1.32).y-4)<.001f,"rapid move reaches destination");
        rapid.update({7,7},5,2,.24,true);
        require(!rapid.walking(2)&&rapid.gridPosition(2).x==7,"special movement owns position");
        require(rapid.externalFrom.x==4&&rapid.externalFrom.y==4,"ice slide starts at visible source");
        track.update({4,3},4,2);fx.visual_damage=1;fx.timer=.9f;
        require(track.sample(2,nullptr,12,&fx).hit==0,"flinch waits until contact");
        fx.timer=.5f;auto hit=track.sample(2.2,nullptr,12,&fx);
        require(hit.pose==Pose::Hit&&hit.hit>0&&hit.dx<0&&hit.dy>0,"contact-synced flinch");
        std::cout<<"PASS "<<actorFrames<<" directional actor frames and motion curves\n";
        require(nextStyle("wasteland").name=="contrast"&&nextStyle("contrast").name=="wasteland","style cycle");
        require(style("unknown").name=="wasteland","style fallback");
        require(zombie(ZombieType::Corruptor)==Sprite::Corruptor&&terrain(Terrain::Fire)==Sprite::Fire&&loot(LootType::HealthPotion)==Sprite::Health,"semantic mapping");
        std::cout<<"PASS "<<validated<<" generated sprite frames across both styles\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
