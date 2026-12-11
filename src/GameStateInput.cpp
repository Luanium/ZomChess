#include "GameStateModule.h"

int GameState::action_cost(InputMode mode) const {
    using namespace GameConstants;
    switch(mode){
        case InputMode::TargetKnife:return Weapons::KNIFE_STAMINA_COST;
        case InputMode::TargetPistol:return Weapons::PISTOL_STAMINA_COST;
        case InputMode::TargetShotgun:return Weapons::SHOTGUN_STAMINA_COST;
        case InputMode::TargetGrenade:return Weapons::GRENADE_STAMINA_COST;
        case InputMode::TargetMolotov:return Weapons::MOLOTOV_STAMINA_COST;
        case InputMode::TargetBait:return Weapons::BAIT_COST;
        case InputMode::TargetMine:return Weapons::MINE_STAMINA_COST;
        case InputMode::TargetWarpBolt:return Weapons::WARP_BOLT_STAMINA_COST;
        default:return TerrainPenalties::LAND_MOVEMENT_COST;
    }
}

bool GameState::can_human_act() const {
    return current_scene==GameScene::Playing && phase==TurnPhase::HumanTurn &&
           human.hp>0 && bait_flights.empty() && !game_over && !game_won && !human.is_paralyzed;
}

bool GameState::handle_board_click(int tx,int ty,float cellSize,float boardOffset){
    using namespace GameConstants;
    if(!can_human_act()||tx<0||tx>=width||ty<0||ty>=height)return false;
    Position target{tx,ty};
    int dx=tx-human.pos.x,dy=ty-human.pos.y;
    bool adjacent=std::max(std::abs(dx),std::abs(dy))==1;
    auto resetKills=[&]{
        kills_this_turn=0;pending_multikill_banner.clear();
        for(auto& z:zombies)if(z->hp>0)z->kill_counted=false;
    };
    if(input_mode==InputMode::MoveMode){
        if(human.stamina==0){end_turn_with_banner();return true;}
        if(!adjacent||human.is_frozen||grid[tx][ty]==Terrain::Wall)return false;
        for(const auto& z:zombies)if(z->hp>0&&z->pos==target)return false;
        const int cost=grid[tx][ty]==Terrain::Water?TerrainPenalties::WATER_MOVEMENT_COST:TerrainPenalties::LAND_MOVEMENT_COST;
        if(human.stamina<cost)return false;
        resetKills();human.pos=target;human.stamina-=cost;sfx("footstep");
        check_fire_interactions();check_mine_interactions();check_loot_pickup();
        if(human.hp>0&&grid[human.pos.x][human.pos.y]==Terrain::Ice){
            bool stun=false;try_ice_slide(true,0,dx,dy,stun);
            if(stun)end_turn_with_banner();
        }
        return true;
    }
    if(human.stamina<action_cost(input_mode))return false;
    if(input_mode==InputMode::TargetBait){
        if(human.bait<=0 || !adjacent)return false;
        const int steps=std::uniform_int_distribution<int>(Weapons::BAIT_MIN_STEPS,Weapons::BAIT_MAX_STEPS)(rng);
        Position landing=human.pos;
        for(int k=1;k<=steps;++k){
            Position p{human.pos.x+dx*k,human.pos.y+dy*k};
            if(p.x<0||p.y<0||p.x>=width||p.y>=height)break;
            if(grid[p.x][p.y]!=Terrain::Wall)landing=p;
        }
        --human.bait; human.stamina-=Weapons::BAIT_COST;
        bait_flights.push_back({human.pos,landing});
        input_mode=InputMode::MoveMode; return true;
    }
    if(input_mode==InputMode::TargetMine){
        if(human.mines<=0)return false;
        const auto cells=get_valid_mine_cells(human.pos);
        if(std::find(cells.begin(),cells.end(),target)==cells.end())return false;
        input_mode=InputMode::MoveMode;resetKills();
        mine_grid[tx][ty]=true;--human.mines;human.stamina-=Weapons::MINE_STAMINA_COST;
        sfx("mine_plant");
        if(grid[tx][ty]==Terrain::Fire){mine_grid[tx][ty]=false;queue_explosion(tx,ty);}
        return true;
    }
    if(!adjacent)return false;
    switch(input_mode){
        case InputMode::TargetWarpBolt:
            if(human.warp_ammo<=0)return false;
            handle_warp_bolt(dx,dy);return true;
        case InputMode::TargetKnife:
            if(std::none_of(zombies.begin(),zombies.end(),[&](const auto& z){return z->hp>0&&z->pos==target;}))return false;
            break;
        case InputMode::TargetPistol:if(human.pistol_ammo<=0)return false;break;
        case InputMode::TargetShotgun:if(human.shotgun_ammo<=0)return false;break;
        case InputMode::TargetGrenade:if(human.grenades<=0)return false;break;
        case InputMode::TargetMolotov:if(human.molotovs<=0)return false;break;
        default:return false;
    }
    handle_weapon_click(tx,ty,cellSize,boardOffset);return true;
}
