#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <sstream>

namespace {
bool iceFor(const GameState& state,bool human,size_t index){
    const auto& ice=state.ice_slide_animation;
    return ice.active&&ice.is_human==human&&(human||ice.zombie_idx==index);
}
bool externalFor(const GameState& state,Position pos,bool human,size_t index){
    float x,y;
    if(getWindAnimGridPos(state,human,index,false,0,false,0,x,y)||iceFor(state,human,index))return true;
    const auto& fx=state.active_fx;
    return fx.type==FXType::WarpBolt&&(pos==fx.warp_origin_before||pos==fx.warp_dest_before);
}
art::GridPoint actorGridPoint(const GameState& state,const art::ActorTrack& track,
                              Position pos,bool human,size_t index,double now){
    float x,y;
    if(getWindAnimGridPos(state,human,index,false,0,false,0,x,y))return {x,y};
    if(iceFor(state,human,index)){
        const auto& ice=state.ice_slide_animation;
        if(ice.current_step>=0&&size_t(ice.current_step)<ice.path.size()){
            const auto to=ice.path[ice.current_step];
            art::GridPoint from=track.externalFrom;
            if(ice.current_step>0){
                const auto prev=ice.path[ice.current_step-1];
                from={float(prev.x),float(prev.y)};
            }
            const float t=ice.step_duration>0?std::clamp(ice.step_timer/ice.step_duration,0.f,1.f):1.f;
            return {from.x+(to.x-from.x)*t,from.y+(to.y-from.y)*t};
        }
    }
    if(externalFor(state,pos,human,index)){
        auto display=getWarpDisplayPos(state,pos);
        return {float(display.x),float(display.y)};
    }
    return track.gridPosition(now);
}
}
void RaylibApp::updateActorArt(double now) {
    if(trackedVisualGeneration!=state.visual_generation){
        trackedVisualGeneration=state.visual_generation;
        humanArtTrack={};zombieArtTracks.clear();
    }
    const auto& motion=boardArt.motion();
    humanArtTrack.update(state.human.pos,state.human.hp,now,motion.humanStepSeconds,
        externalFor(state,state.human.pos,true,0));
    zombieArtTracks.resize(state.zombies.size());
    for(size_t i=0;i<state.zombies.size();++i){
        const auto& z=*state.zombies[i];
        auto& track=zombieArtTracks[i];
        track.update(z.pos,z.hp,now,motion.zombieStepSeconds,externalFor(state,z.pos,false,i));
        track.bump(z.scent.bumpSerial,z.scent.bumpDirection,now);
    }
}

void RaylibApp::renderBoard() {
    const double artTime = GetTime();
    const auto& palette = boardArt.palette();
    updateActorArt(artTime);
    // Resolve the latest cue for each actor. The backing FX containers
    // are stable throughout this render call. Do not retain these pointers.
    const auto cueFor=[&](int actor)->const VisualFX*{
        if(state.active_fx.timer>0 && state.active_fx.visual_actor==actor &&
           art::poseFor(state.active_fx.type)!=art::Pose::Idle)return &state.active_fx;
        for(auto it=state.attack_animations.rbegin();it!=state.attack_animations.rend();++it)
            if(it->timer>0&&it->visual_actor==actor)return &*it;
        return nullptr;
    };
    const auto impactFor=[&](int actor)->const VisualFX*{
        if(state.active_fx.type==FXType::Knife&&state.active_fx.timer>0&&state.active_fx.visual_target==actor&&state.active_fx.visual_damage>0)return &state.active_fx;
        for(auto it=state.attack_animations.rbegin();it!=state.attack_animations.rend();++it)
            if(it->timer>0&&it->visual_target==actor&&it->visual_damage>0)return &*it;
        return nullptr;
    };
    // Update facing even for offscreen actors so panning never resets orientation.
    if(auto cue=cueFor(VisualFX::HumanActor))
        humanArtTrack.facing=art::facingFor(cue->visual_direction.x,cue->visual_direction.y,humanArtTrack.facing);
    for(const auto& cue:state.attack_animations)
        if(cue.visual_actor>=0&&size_t(cue.visual_actor)<zombieArtTracks.size())
            zombieArtTracks[cue.visual_actor].facing=art::facingFor(cue.visual_direction.x,cue.visual_direction.y,zombieArtTracks[cue.visual_actor].facing);
    if(auto& fx=state.active_fx;fx.timer>0&&art::poseFor(fx.type)!=art::Pose::Idle&&fx.visual_actor>=0&&size_t(fx.visual_actor)<zombieArtTracks.size())
        zombieArtTracks[fx.visual_actor].facing=art::facingFor(fx.visual_direction.x,fx.visual_direction.y,zombieArtTracks[fx.visual_actor].facing);
    const auto actionFor=[&](int actor,Position pos){
        const auto* cue=cueFor(actor);
        // Rapid input may move the Human before a previous FX has ended.
        // Never replay an old attack pose from a different cell; shooting may
        // legitimately change logical position (shotgun recoil/warp).
        if(cue&&cue->visual_origin!=pos&&art::poseFor(cue->type)!=art::Pose::Shoot)return static_cast<const VisualFX*>(nullptr);
        return cue;
    };
    DrawRectangleRec({boardOffset-3,boardOffset-3,VIEW_CELLS*cellSize+4,VIEW_CELLS*cellSize+4},palette.ink);
    DrawRectangleLinesEx({boardOffset-3,boardOffset-3,VIEW_CELLS*cellSize+4,VIEW_CELLS*cellSize+4},1,palette.metal);
    auto drawVitals = [&](float x,float y,int hp,bool burning,bool frozen,bool paralyzed) {
        const char* number=TextFormat("%d",hp);
        const float tw=MeasureTextEx(gameFont,number,12,1).x;
        DrawRectangleRec({x+34-tw-3,y-1,tw+4,13},Color{12,16,24,235});
        DrawText(number,x+34-tw-1,y-1,12,RAYWHITE);
        float sy=y-1;
        auto tag=[&](const char* text,Color color){
            DrawRectangleRec({x,sy,10,10},Color{12,16,24,240});
            DrawText(text,x+1,sy-1,10,color);sy+=10;
        };
        if(burning)tag("B",palette.flame);
        if(frozen)tag("F",palette.frost);
        if(paralyzed)tag("P",palette.shock);
    };
    // Index first applicable transition once per frame, preserving the
    // original first-match rule and reducing O(visible cells * transitions).
    std::array<const TerrainTransitionAnimation*, VIEW_CELLS * VIEW_CELLS> transitions{};
    for (const auto& trans : state.terrain_transitions) {
        const int lx = trans.pos.x - viewX, ly = trans.pos.y - viewY;
        if (lx < 0 || lx >= VIEW_CELLS || ly < 0 || ly >= VIEW_CELLS ||
            trans.pos.x < 0 || trans.pos.x >= state.width || trans.pos.y < 0 || trans.pos.y >= state.height) continue;
        auto& slot = transitions[lx * VIEW_CELLS + ly];
        if (!slot && trans.to_terrain == state.grid[trans.pos.x][trans.pos.y]) slot = &trans;
    }
    for (int lx = 0; lx < VIEW_CELLS; ++lx) {
        for (int ly = 0; ly < VIEW_CELLS; ++ly) {
            int x = viewX + lx;
            int y = viewY + ly;
            if (x >= state.width || y >= state.height) continue;
            const float tx=lx*cellSize+boardOffset,ty=ly*cellSize+boardOffset;
            boardArt.tile(state.grid[x][y],{tx,ty,cellSize-2,cellSize-2},x,y,artTime,transitions[lx * VIEW_CELLS + ly]);
            if (state.mine_grid[x][y])
                boardArt.item(art::Sprite::Mine,{tx+8,ty+13,24,24},artTime,art::visualHash(x,y));
        }
    }

    // ── Column/row coordinate labels ──
    for (int lx = 0; lx < VIEW_CELLS; ++lx) {
        int mapX = viewX + lx;
        if (mapX >= state.width) continue;
        DrawText(TextFormat("%d", mapX + 1), (int)(lx * cellSize + boardOffset + cellSize * 0.35f), (int)(boardOffset - 16), 12, Color{180,190,205,255});
    }
    for (int ly = 0; ly < VIEW_CELLS; ++ly) {
        int mapY = viewY + ly;
        if (mapY >= state.height) continue;
        DrawText(TextFormat("%d", mapY + 1), (int)(boardOffset - 16), (int)(ly * cellSize + boardOffset + cellSize * 0.28f), 12, Color{180,190,205,255});
    }

    // Count canonical loot positions in one reusable contiguous buffer.
    // Negate a count after drawing, so invisible earlier drops do not
    // suppress a later visible drop animated from the same tile.
    const auto validLootPos = [&](Position p) {
        return p.x >= 0 && p.x < state.width && p.y >= 0 && p.y < state.height;
    };
    const auto lootIndex = [&](Position p) { return static_cast<size_t>(p.x) * state.height + p.y; };
    if (!state.loot_drops.empty()) {
        lootTileCounts.assign(static_cast<size_t>(state.width) * state.height, 0);
        for (const auto& ld : state.loot_drops) {
            if (validLootPos(ld.pos)) ++lootTileCounts[lootIndex(ld.pos)];
        }
    }

    for (size_t li = 0; li < state.loot_drops.size(); ++li) {
        const auto& ld = state.loot_drops[li];
        float animGX, animGY;
        bool windAnim = getWindAnimGridPos(state, false, 0, true, li, false, 0, animGX, animGY);
        float gx = windAnim ? animGX : (float)ld.pos.x;
        float gy = windAnim ? animGY : (float)ld.pos.y;
        int llx = (int)std::floor(gx) - viewX, lly = (int)std::floor(gy) - viewY;
        if (llx < 0 || llx >= VIEW_CELLS || lly < 0 || lly >= VIEW_CELLS) continue;

        // Only draw one icon per tile — skip duplicates
        if (!validLootPos(ld.pos)) continue;
        auto& tileCount = lootTileCounts[lootIndex(ld.pos)];
        if (tileCount <= 0) continue;
        const int count = tileCount;
        tileCount = -tileCount;

        int lx = (int)((gx - viewX) * cellSize + boardOffset);
        int ly = (int)((gy - viewY) * cellSize + boardOffset);
        // Loot remains unidentified until pickup; do not reveal its type.
        boardArt.item(art::Sprite::Mystery,{float(lx+4),float(ly+5),32,32},artTime,art::visualHash(ld.pos.x,ld.pos.y));
        DrawText("?",lx+26,ly+2,12,palette.gold);

        // Draw stack count badge in the bottom-right corner when more than one drop
        if (count > 1) {
            const char* countStr = TextFormat("%d", count);
            int badgeSize = 14;
            int bx = lx + (int)(cellSize - 8) - badgeSize + 2;
            int by = ly + (int)(cellSize - 8) - badgeSize + 2;
            DrawRectangle(bx - 1, by - 1, badgeSize + 2, badgeSize + 2, Color{20, 20, 20, 220});
            DrawText(countStr, bx + 1, by, badgeSize - 2, Color{255, 220, 60, 255});
        }
    }

    for (size_t gi = 0; gi < state.active_grenades.size(); ++gi) {
        const auto& g = state.active_grenades[gi];
        if (!g.active) continue;
        // The airborne sprite represents this grenade until touchdown.
        if(state.active_fx.type==FXType::GrenadeFly&&state.active_fx.timer>0&&
           state.active_fx.visual_grenade==gi&&
           (g.thrown_by_human?state.active_fx.visual_actor==VisualFX::HumanActor:
               state.active_fx.visual_actor==static_cast<int>(g.owner_zombie_idx))&&
           g.pos.x==int((state.active_fx.end_p.x-boardOffset)/cellSize)&&
           g.pos.y==int((state.active_fx.end_p.y-boardOffset)/cellSize)&&
           art::elapsed(state.active_fx)<art::ThrowLanding)continue;
        float animGX, animGY;
        bool windAnim = getWindAnimGridPos(state, false, 0, false, 0, true, gi, animGX, animGY);
        float gx = windAnim ? animGX : (float)g.pos.x;
        float gy = windAnim ? animGY : (float)g.pos.y;
        int glx = (int)std::floor(gx) - viewX, gly = (int)std::floor(gy) - viewY;
        if (glx < 0 || glx >= VIEW_CELLS || gly < 0 || gly >= VIEW_CELLS) continue;
        boardArt.item(art::Sprite::Grenade,{(gx-viewX)*cellSize+boardOffset+8,(gy-viewY)*cellSize+boardOffset+8,24,24},artTime,static_cast<unsigned>(gi));
    }

    BeginScissorMode(int(boardOffset),int(boardOffset),int(VIEW_CELLS*cellSize),int(VIEW_CELLS*cellSize));
    for (size_t zi = 0; zi < state.zombies.size(); ++zi) {
        const auto& z = state.zombies[zi];
        if (z->hp <= 0) continue;
        const auto point=actorGridPoint(state,zombieArtTracks[zi],z->pos,false,zi,artTime);
        const float lx=point.x-viewX,ly=point.y-viewY;
        if(lx<=-1||lx>=VIEW_CELLS||ly<=-1||ly>=VIEW_CELLS)continue;
        const float zx=lx*cellSize+boardOffset+3,zy=ly*cellSize+boardOffset+3;
        const bool external=externalFor(state,z->pos,false,zi);
        const auto* cue = actionFor(static_cast<int>(zi),z->pos);
        const bool active = cue || (state.phase == TurnPhase::ZombieAnimating &&
            state.attack_animations.empty() && zi == state.active_zombie_idx);
        auto sample = zombieArtTracks[zi].sample(artTime,cue,boardArt.motion().meleeLunge,
            impactFor(static_cast<int>(zi)),!external);
        // Existing 0.2-second pending-attack delay already gives us anticipation
        // time. Show the attacker facing its target, without delaying damage.
        if(!cue && active && z->pending_attack && !z->is_paralyzed && !zombieArtTracks[zi].walking(artTime)){
            const int dx=state.human.pos.x-z->pos.x,dy=state.human.pos.y-z->pos.y;
            if(std::abs(dx)<=1&&std::abs(dy)<=1&&(dx||dy)){
                sample.facing=art::facingFor(dx,dy,sample.facing);
                zombieArtTracks[zi].facing=sample.facing;
                sample.pose=std::abs(dx)+std::abs(dy)==1?art::Pose::Bite:art::Pose::Scratch;
                sample.frame=0;sample.dx=0;sample.dy=0;
            }
        }
        boardArt.actor(art::zombie(z->type),{zx,zy,cellSize-6,cellSize-6},artTime,static_cast<unsigned>(zi),
            active,z->is_burning,z->is_frozen,z->is_paralyzed,sample);
        drawVitals(zx,zy,z->hp,z->is_burning,z->is_frozen,z->is_paralyzed);

        // Inventory attachments represent every weapon type actually carried.
        // Consume an item in the engine and its marker disappears immediately.
        if(z->type==ZombieType::Clever){
            struct Gear {art::Sprite sprite;int count;};
            const std::array<Gear,6> gear{{
                {art::Sprite::Pistol,z->pistol_ammo},{art::Sprite::Shotgun,z->shotgun_ammo},
                {art::Sprite::Grenade,z->grenades},{art::Sprite::Molotov,z->molotovs},
                {art::Sprite::Mine,z->mines},{art::Sprite::Warp,z->warp_ammo}
            }};
            // The first carried item is visibly attached at the hand/hip
            // when idle. Attack/throw poses already include their held item.
            if(sample.pose==art::Pose::Idle||sample.pose==art::Pose::Step){
                for(const auto& item:gear)if(item.count>0){
                    const float held=GameConstants::Presentation::EQUIPMENT_HELD_SIZE;
                    const float hx=zx+(sample.facing==art::Facing::Left?0.f:cellSize-6-held)+sample.dx;
                    boardArt.draw(item.sprite,{hx,zy+12+sample.dy,held,held},0,
                        z->is_frozen?Color{172,226,255,255}:WHITE);
                    break;
                }
            }
            int slot=0;
            const float icon=GameConstants::Presentation::EQUIPMENT_ICON_SIZE;
            for(const auto& item:gear)if(item.count>0){
                const float x=zx+slot%3*icon,y=zy+cellSize-6-icon*(1+slot/3);
                DrawRectangleRec({x,y,icon,icon},Color{12,16,24,225});
                boardArt.draw(item.sprite,{x,y,icon,icon});
                ++slot;
            }
        }
    }

    {
        const auto point=actorGridPoint(state,humanArtTrack,state.human.pos,true,0,artTime);
        const float lx=point.x-viewX,ly=point.y-viewY;
        const float hx=lx*cellSize+boardOffset+3,hy=ly*cellSize+boardOffset+3;
        const bool external=externalFor(state,state.human.pos,true,0);
        if(lx>-1&&lx<VIEW_CELLS&&ly>-1&&ly<VIEW_CELLS){
            float hw = cellSize - 6.0f;

            const bool alive=state.human.hp>0;
            if(!training.active&&(state.game_over||state.game_won)){
                float t=endingElapsed;
                if(!alive){
                    float fall=std::clamp(t/.65f,0.f,1.f);
                    float rise=std::clamp((t-1.1f)/.8f,0.f,1.f);
                    auto sprite=t<1.1f?art::Sprite::Human:art::Sprite::Clever;
                    boardArt.draw(sprite,{hx,hy,hw,hw},0,WHITE,90.f*(t<1.1f?fall:1.f-rise));
                }else if(state.game_won){
                    float jump=std::abs(std::sin(std::min(t,1.8f)*3.14159265f/ .6f))*9.f;
                    boardArt.drawActor(art::Sprite::Human,{hx,hy-jump,hw,hw},art::Facing::Down,art::Pose::Idle,int(t*8)%3);
                    boardArt.burst({hx+hw/2,hy},std::fmod(t,.6f)/.6f,palette.gold,42,24);
                }else boardArt.drawActor(art::Sprite::Human,{hx,hy,hw,hw},art::Facing::Down,art::Pose::Idle,0);
            }else{
            boardArt.actor(art::Sprite::Human,{hx,hy,hw,hw},artTime,0,false,state.human.is_burning,state.human.is_frozen,state.human.is_paralyzed,humanArtTrack.sample(artTime,actionFor(VisualFX::HumanActor,state.human.pos),boardArt.motion().meleeLunge,impactFor(VisualFX::HumanActor),!external));
            float hpRatio=std::clamp(float(state.human.hp)/std::max(1,state.active_config.human_hp),0.0f,1.0f);
            Color humanMarker=hpRatio<.35f?palette.blood:palette.accent;
            if(alive)boardArt.corners({hx-1,hy-1,hw+2,hw+2},humanMarker,7);
            drawVitals(hx,hy,state.human.hp,state.human.is_burning,state.human.is_frozen,state.human.is_paralyzed);
            int stamina=std::clamp(state.human.stamina,0,10);
            DrawRectangleRec({hx+2,hy+hw-3,30,4},palette.ink);
            for(int d=0;d<stamina;++d)DrawRectangleRec({hx+2+d*3.0f,hy+hw-3,2,3},palette.accent);
            }
        }
    }

    // Independent pickup reveal. Follow the rendered actor, not the logical
    // tile, while walking; use the last pickup tile if the collector is dead.
    // Draw before dark-cloud masking so no hidden inventory is revealed.
    for(const auto& reveal:state.loot_pickup_fx){
        if(reveal.age<reveal.delay)continue;
        const float t=std::clamp((reveal.age-reveal.delay)/GameConstants::Presentation::LOOT_REVEAL_DURATION,0.f,1.f);
        art::GridPoint point{float(reveal.tile.x),float(reveal.tile.y)};
        Position logical=reveal.tile;
        if(reveal.actor==VisualFX::HumanActor&&state.human.hp>0){
            logical=state.human.pos;point=actorGridPoint(state,humanArtTrack,logical,true,0,artTime);
        }else if(reveal.actor>=0&&size_t(reveal.actor)<state.zombies.size()&&state.zombies[reveal.actor]->hp>0){
            logical=state.zombies[reveal.actor]->pos;
            point=actorGridPoint(state,zombieArtTracks[reveal.actor],logical,false,reveal.actor,artTime);
        }
        if(state.dark_cloud_active&&logical!=state.human.pos){
            bool lit=false;
            for(int dx=-1;dx<=1&&!lit;++dx)for(int dy=-1;dy<=1;++dy){
                int x=logical.x+dx,y=logical.y+dy;
                if(x>=0&&x<state.width&&y>=0&&y<state.height&&state.grid[x][y]==Terrain::Fire)lit=true;
            }
            if(reveal.actor>=0&&size_t(reveal.actor)<state.zombies.size()&&state.zombies[reveal.actor]->is_burning)lit=true;
            if(!lit)continue;
        }
        const float gx=point.x-viewX,gy=point.y-viewY;
        if(gx<-.5f||gy<-.5f||gx>=VIEW_CELLS||gy>=VIEW_CELLS)continue;
        const float size=GameConstants::Presentation::LOOT_REVEAL_ICON_SIZE;
        const float x=std::clamp(boardOffset+gx*cellSize+cellSize/2,boardOffset+size,boardOffset+VIEW_CELLS*cellSize-size);
        const float y=std::clamp(boardOffset+gy*cellSize+cellSize/2-GameConstants::Presentation::LOOT_REVEAL_RISE*(1-(1-t)*(1-t)),boardOffset+size,boardOffset+VIEW_CELLS*cellSize-size);
        const float alpha=std::min(1.f,(1-t)*4.f);
        auto fade=[&](Color color){color.a=static_cast<unsigned char>(color.a*alpha);return color;};
        const char* label="";
        switch(reveal.type){
            case LootType::HealthPotion:label=TextFormat("+%d HP",reveal.amount);break;
            case LootType::StaminaPotion:label=reveal.actor==VisualFX::HumanActor?TextFormat("ST %d",reveal.amount):"+1 TURN";break;
            case LootType::Bait:label="+1 BAIT";break;
            case LootType::Junk:break;
            default:label=TextFormat("+%d",reveal.amount);break;
        }
        const Color color=reveal.type==LootType::Junk?palette.metal:reveal.type==LootType::HealthPotion?palette.accent:palette.gold;
        const bool hasLabel=label[0]!=0;
        const float labelW=hasLabel?float(MeasureText(label,11)):0.f;
        const float badgeH=size+(hasLabel?16.f:4.f);
        const float bw=std::max(size+6,labelW+8);
        const float bx=std::clamp(x-bw/2,boardOffset,boardOffset+VIEW_CELLS*cellSize-bw);
        const float by=std::clamp(y-size/2-2,boardOffset,boardOffset+VIEW_CELLS*cellSize-badgeH);
        DrawRectangleRounded({bx,by,bw,badgeH},.25f,4,fade(Color{12,16,24,235}));
        DrawRectangleLinesEx({bx,by,bw,badgeH},1,fade(color));
        boardArt.draw(art::loot(reveal.type),{bx+(bw-size)/2,by+2,size,size},int(t*3),fade(WHITE));
        if(hasLabel)DrawText(label,int(bx+(bw-labelW)/2),int(by+size+3),11,fade(color));
        if(t<.5f)boardArt.burst({x,y},t*2,color,art::visualHash(reveal.tile.x,reveal.tile.y,unsigned(reveal.type)),12);
    }
    if(state.airstrike_flyover_remaining>0.f){
        const float t=1.f-state.airstrike_flyover_remaining/GameConstants::Presentation::AIRSTRIKE_FLYOVER_SECONDS;
        using namespace GameConstants::Presentation;
        const float scale=cellSize*.95f;
        const float mx=state.width*.5f, my=state.height*.5f;
        const float ax=state.airstrike_aim.x+.5f, ay=state.airstrike_aim.y+.5f;
        float dx=ax-mx, dy=ay-my;
        const float length=std::hypot(dx,dy);
        if(length<.0001f){dx=1.f;dy=0.f;}else{dx/=length;dy/=length;}
        // Intersect the radial line with the full map, not the camera viewport.
        const float rx=std::abs(dx)>1e-6f?mx/std::abs(dx):1e9f;
        const float ry=std::abs(dy)>1e-6f?my/std::abs(dy):1e9f;
        const float extent=std::min(rx,ry)+3.5f;
        const float aimDistance=length;
        const float along=t<AIRSTRIKE_RELEASE_FRACTION
            ? -extent+(aimDistance+extent)*t/AIRSTRIKE_RELEASE_FRACTION
            : aimDistance+(extent-aimDistance)*(t-AIRSTRIKE_RELEASE_FRACTION)/(1.f-AIRSTRIKE_RELEASE_FRACTION);
        const float cx=boardOffset+(mx+dx*along-viewX)*cellSize;
        const float cy=boardOffset+(my+dy*along-viewY)*cellSize;
        const float cs=dx, sn=dy;
        auto point=[&](float x,float y){return Vector2{cx+scale*(x*cs-y*sn),cy+scale*(x*sn+y*cs)};};
        // Top-down aircraft silhouette: swept wings, fuselage and tail.
        auto tri=[&](Vector2 a,Vector2 b,Vector2 c,Color color){
            if((b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x)>0.f)std::swap(b,c);
            DrawTriangle(a,b,c,color);
        };
        auto quad=[&](Vector2 a,Vector2 b,Vector2 c,Vector2 d,Color color){
            tri(a,b,c,color);tri(a,c,d,color);
        };
        for(int layer=2;layer>=0;--layer){
            const float spread=1.f+layer*.045f;
            auto p=[&](float x,float y){return point(x*spread,y*spread);};
            Color shadow{8,10,15,static_cast<unsigned char>(layer==0?105:25)};
            // Angular twin-tail strike fighter: pointed nose, broad swept delta wings.
            tri(p(2.55f,0),p(.65f,-.34f),p(.65f,.34f),shadow);
            quad(p(.65f,-.34f),p(-1.85f,-.43f),p(-1.85f,.43f),p(.65f,.34f),shadow);
            for(float side:{-1.f,1.f}){
                auto q=[&](float x,float y){return p(x,y*side);};
                quad(q(.95f,.25f),q(-.95f,1.95f),q(-1.48f,1.86f),q(-.82f,.35f),shadow);
                tri(q(-.95f,.35f),q(-1.48f,1.86f),q(-1.62f,.35f),shadow);
                quad(q(-1.35f,.25f),q(-2.15f,1.03f),q(-2.48f,.94f),q(-2.12f,.25f),shadow);
                quad(q(-1.05f,.24f),q(-2.25f,.24f),q(-2.25f,.54f),q(-1.05f,.54f),shadow);
                tri(q(-1.25f,.48f),q(-2.32f,.78f),q(-2.1f,.43f),shadow);
            }
        }
        if(t>=AIRSTRIKE_RELEASE_FRACTION && t<AIRSTRIKE_IMPACT_FRACTION){
            const float u=std::clamp((t-AIRSTRIKE_RELEASE_FRACTION)/(AIRSTRIKE_IMPACT_FRACTION-AIRSTRIKE_RELEASE_FRACTION),0.f,1.f);
            const float drift=u*u;
            const float gx=ax+(state.airstrike_impact.x-state.airstrike_aim.x)*drift;
            const float gy=ay+(state.airstrike_impact.y-state.airstrike_aim.y)*drift;
            const float bx=boardOffset+(gx-viewX)*cellSize;
            const float by=boardOffset+(gy-viewY)*cellSize;
            const float altitude=cellSize*2.1f*(1.f-u*u);
            const float size=cellSize*(.18f+.13f*u);
            DrawEllipse(int(bx),int(by),size*.75f,size*.4f,Color{8,10,15,120});
            const float sy=by-altitude;
            DrawLineEx({bx,sy-size*1.6f},{bx,sy-size*.4f},size*.45f,Color{160,167,174,210});
            DrawEllipse(int(bx),int(sy),size*.55f,size,Color{38,43,48,255});
            DrawEllipse(int(bx-size*.15f),int(sy-size*.2f),size*.15f,size*.65f,Color{115,125,133,255});
            DrawTriangle({bx-size*.65f,sy-size*.75f},{bx+size*.65f,sy-size*.75f},{bx,sy-size*.2f},Color{74,82,89,255});
        }
    }
    EndScissorMode();
    if (state.dark_cloud_active && state.active_fx.type != FXType::DarkCloud) {
        std::array<bool, VIEW_CELLS * VIEW_CELLS> fireLit{};
        const auto markLit = [&](int x, int y) {
            const int lx = x - viewX, ly = y - viewY;
            if (lx >= 0 && lx < VIEW_CELLS && ly >= 0 && ly < VIEW_CELLS)
                fireLit[lx * VIEW_CELLS + ly] = true;
        };
        // A fire can only light a visible tile from within a one-cell halo.
        const int all8[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
        for (int x = std::max(0, viewX - 1); x < std::min(state.width, viewX + VIEW_CELLS + 1); ++x) {
            for (int y = std::max(0, viewY - 1); y < std::min(state.height, viewY + VIEW_CELLS + 1); ++y) {
                if (state.grid[x][y] != Terrain::Fire) continue;
                markLit(x,y);
                for (const auto& d : all8) markLit(x + d[0], y + d[1]);
            }
        }
        for (const auto& z : state.zombies) if (z->hp > 0 && z->is_burning) markLit(z->pos.x,z->pos.y);
        if (state.human.hp > 0 && state.human.is_burning) markLit(state.human.pos.x,state.human.pos.y);

        for (int lx = 0; lx < VIEW_CELLS; ++lx) {
            for (int ly = 0; ly < VIEW_CELLS; ++ly) {
                int x = viewX + lx, y = viewY + ly;
                if (x < 0 || x >= state.width || y < 0 || y >= state.height) continue;
                bool is_human_here = (state.human.hp > 0 && state.human.pos.x == x && state.human.pos.y == y);
                bool should_darken = !fireLit[lx * VIEW_CELLS + ly] && !is_human_here;
                if (should_darken) {
                    DrawRectangle((int)(lx * cellSize + boardOffset), (int)(ly * cellSize + boardOffset),
                                  (int)(cellSize - 2), (int)(cellSize - 2), Color{0, 0, 0, 254});
                }
            }
        }
    }

    // ── Directional arrows around Human — always on top, never hidden by Dark Cloud ──
    if (!state.game_over && !state.game_won && state.phase == TurnPhase::HumanTurn && !state.human.is_paralyzed &&
        ((state.input_mode == InputMode::MoveMode && !state.human.is_frozen) ||
         state.input_mode == InputMode::TargetKnife ||
         state.input_mode == InputMode::TargetPistol ||
         state.input_mode == InputMode::TargetShotgun ||
         state.input_mode == InputMode::TargetGrenade ||
         state.input_mode == InputMode::TargetMolotov ||
         state.input_mode == InputMode::TargetBait ||
         state.input_mode == InputMode::TargetWarpBolt)) {
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                if (dx == 0 && dy == 0) continue;
                int nx = state.human.pos.x + dx;
                int ny = state.human.pos.y + dy;
                if (nx < 0 || nx >= state.width || ny < 0 || ny >= state.height) continue;

                if (state.input_mode == InputMode::MoveMode) {
                    if (state.grid[nx][ny] == Terrain::Wall) continue;
                    bool blocked = false;
                    for (const auto& z : state.zombies) {
                        if (z->hp > 0 && z->pos == Position{nx, ny}) { blocked = true; break; }
                    }
                    if (blocked) continue;
                    int cost = (state.grid[nx][ny] == Terrain::Water) ? 2 : 1;
                    if (state.human.stamina < cost) continue;
                }
                if (state.input_mode == InputMode::TargetKnife) {
                    bool hasZ = false;
                    for (const auto& z : state.zombies) {
                        if (z->hp > 0 && z->pos == Position{nx, ny}) { hasZ = true; break; }
                    }
                    if (!hasZ || state.human.stamina < state.action_cost(InputMode::TargetKnife)) continue;
                }

                int ovx = nx - viewX, ovy = ny - viewY;
                if (ovx < 0 || ovx >= VIEW_CELLS || ovy < 0 || ovy >= VIEW_CELLS) continue;

                float humanCX = (state.human.pos.x - viewX) * cellSize + boardOffset + cellSize / 2.0f;
                float humanCY = (state.human.pos.y - viewY) * cellSize + boardOffset + cellSize / 2.0f;
                float targetCX = ovx * cellSize + boardOffset + cellSize / 2.0f;
                float targetCY = ovy * cellSize + boardOffset + cellSize / 2.0f;
                // Pull arrow position toward Human (35% of the way from target to human)
                const float PULL_FACTOR = 0.2f;
                float acx = targetCX + (humanCX - targetCX) * PULL_FACTOR;
                float acy = targetCY + (humanCY - targetCY) * PULL_FACTOR;
                float angle = atan2f((float)dy, (float)dx);
                float pulse = 1.0f + 0.15f * sinf(GetTime() * 15.0f);
                float size = (state.input_mode == InputMode::TargetKnife ? 5.5f : 7.0f) * pulse;

                Color arrowColor;
                if (state.input_mode == InputMode::MoveMode) arrowColor = Color{255, 220, 50, 230};
                else if (state.input_mode == InputMode::TargetKnife) arrowColor = Color{200, 100, 255, 250};
                else if (state.input_mode == InputMode::TargetPistol || state.input_mode == InputMode::TargetShotgun) arrowColor = Color{255, 60, 60, 230};
                else if (state.input_mode == InputMode::TargetWarpBolt) arrowColor = Color{150, 40, 255, 240};
                else arrowColor = Color{60, 255, 60, 230};

                Vector2 p1 = { acx + cosf(angle) * size,        acy + sinf(angle) * size };
                Vector2 p2 = { acx + cosf(angle - 2.0f) * size, acy + sinf(angle - 2.0f) * size };
                Vector2 p3 = { acx + cosf(angle + 2.0f) * size, acy + sinf(angle + 2.0f) * size };
                boardArt.corners({ovx*cellSize+boardOffset+1,ovy*cellSize+boardOffset+1,cellSize-4,cellSize-4},Fade(arrowColor,.55f),5);
                DrawTriangle(p1, p2, p3, arrowColor);
            }
        }
    }


    for(const auto& b:state.baits) if(b.x>=viewX && b.x<viewX+VIEW_CELLS && b.y>=viewY && b.y<viewY+VIEW_CELLS) boardArt.draw(art::Sprite::Bait,{(b.x-viewX)*cellSize+boardOffset+8,(b.y-viewY)*cellSize+boardOffset+8,24,24});
    // ── Mine placement highlights — shown when player selects Mine weapon ──
    if (!state.game_over && !state.game_won && state.phase == TurnPhase::HumanTurn && !state.human.is_paralyzed &&
        state.input_mode == InputMode::TargetMine) {
        auto valid_mine_cells = state.get_valid_mine_cells(state.human.pos);
        float pulse = 0.55f + 0.45f * sinf((float)GetTime() * 6.0f);
        unsigned char highlight_alpha = (unsigned char)(pulse * 180.0f);
        for (const auto& vc : valid_mine_cells) {
            int ovx = vc.x - viewX, ovy = vc.y - viewY;
            if (ovx < 0 || ovx >= VIEW_CELLS || ovy < 0 || ovy >= VIEW_CELLS) continue;
            float rx = ovx * cellSize + boardOffset;
            float ry = ovy * cellSize + boardOffset;
            // Pulsing amber/orange tile overlay
            DrawRectangle((int)rx, (int)ry, (int)(cellSize - 2), (int)(cellSize - 2),
                          Color{255, 180, 30, highlight_alpha});
            // Bright border
            DrawRectangleLinesEx({rx, ry, cellSize - 2.0f, cellSize - 2.0f}, 2.0f,
                                 Color{255, 220, 60, 220});
            // Small mine icon indicator (crosshair dot)
            float cx = rx + (cellSize - 2.0f) * 0.5f;
            float cy = ry + (cellSize - 2.0f) * 0.5f;
            boardArt.draw(art::Sprite::Mine,{cx-8,cy-8,16,16},0,Color{255,255,255,210});
        }
    }

}

void RaylibApp::renderScrollbars() {
    // ── Horizontal scrollbar (below board) ──
    {
        static bool hDragging = false;
        static float hDragStartMouseX = 0.0f;
        static float hDragStartPct = 0.0f;

        int maxViewX = std::max(0, state.width - VIEW_CELLS);
        float trackW = VIEW_CELLS * cellSize;
        Rectangle hTrack = { boardOffset, boardOffset + VIEW_CELLS * cellSize + 6, trackW, scrollThickness };
        DrawRectangleRounded(hTrack, 0.5f, 4, Color{40,40,40,255});
        if (maxViewX > 0) {
            float thumbW = std::max(30.0f, (float)VIEW_CELLS / state.width * trackW);
            float curPct = (float)viewX / maxViewX;
            float thumbX = hTrack.x + curPct * (trackW - thumbW);
            Rectangle hThumb = { thumbX, hTrack.y, thumbW, scrollThickness };
            bool hHover = CheckCollisionPointRec(mouse, hThumb);
            DrawRectangleRounded(hThumb, 0.5f, 4, hHover ? Color{170,170,170,255} : Color{110,110,110,255});

            if (mouseDown) {
                if (!hDragging && CheckCollisionPointRec(mouse, hThumb)) {
                    hDragging = true;
                    hDragStartMouseX = mouse.x;
                    hDragStartPct = curPct;
                }
                if (hDragging) {
                    float deltaPx = mouse.x - hDragStartMouseX;
                    float deltaPct = deltaPx / (trackW - thumbW);
                    float newPct = std::max(0.0f, std::min(1.0f, hDragStartPct + deltaPct));
                    viewX = (int)std::round(newPct * maxViewX);
                }
            } else {
                hDragging = false;
            }
        }
    }

    // ── Vertical scrollbar (right of board) ──
    {
        static bool vDragging = false;
        static float vDragStartMouseY = 0.0f;
        static float vDragStartPct = 0.0f;

        int maxViewY = std::max(0, state.height - VIEW_CELLS);
        float trackH = VIEW_CELLS * cellSize;
        Rectangle vTrack = { boardOffset + VIEW_CELLS * cellSize + 6, boardOffset, scrollThickness, trackH };
        DrawRectangleRounded(vTrack, 0.5f, 4, Color{40,40,40,255});
        if (maxViewY > 0) {
            float thumbH = std::max(30.0f, (float)VIEW_CELLS / state.height * trackH);
            float curPct = (float)viewY / maxViewY;
            float thumbY = vTrack.y + curPct * (trackH - thumbH);
            Rectangle vThumb = { vTrack.x, thumbY, scrollThickness, thumbH };
            bool vHover = CheckCollisionPointRec(mouse, vThumb);
            DrawRectangleRounded(vThumb, 0.5f, 4, vHover ? Color{170,170,170,255} : Color{110,110,110,255});

            if (mouseDown) {
                if (!vDragging && CheckCollisionPointRec(mouse, vThumb)) {
                    vDragging = true;
                    vDragStartMouseY = mouse.y;
                    vDragStartPct = curPct;
                }
                if (vDragging) {
                    float deltaPx = mouse.y - vDragStartMouseY;
                    float deltaPct = deltaPx / (trackH - thumbH);
                    float newPct = std::max(0.0f, std::min(1.0f, vDragStartPct + deltaPct));
                    viewY = (int)std::round(newPct * maxViewY);
                }
            } else {
                vDragging = false;
            }
        }
    }
}
