#include "CleverTactics.h"
#include <algorithm>
#include <cmath>

namespace ai {
namespace {
using namespace GameConstants;
bool inside(const GameState& s,Position p){return p.x>=0&&p.x<s.width&&p.y>=0&&p.y<s.height;}
int dist(Position a,Position b){return std::max(std::abs(a.x-b.x),std::abs(a.y-b.y));}
Position at(Position o,Position d,int step=1){return {o.x+d.x*step,o.y+d.y*step};}
bool wall(const GameState& s,Position p){return !inside(s,p)||s.grid[p.x][p.y]==Terrain::Wall;}
bool mine(const GameState& s,Position p){return s.mine_grid[p.x][p.y]&&!s.mine_deactivated[p.x][p.y];}
bool ally(const GameState& s,Position p,size_t idx){
    for(size_t i=0;i<s.zombies.size();++i)if(i!=idx&&s.zombies[i]->hp>0&&s.zombies[i]->pos==p)return true;
    return false;
}
double humanValue(const GameState& s,int damage){
    if(damage<=0)return 0;
    return damage+(damage>=s.human.hp?Zombies::CLEVER_LETHAL_BONUS:0);
}
int blastDamage(const GameState& s,Position center,Position target){
    int radius=Weapons::GRENADE_HUMAN_RADIUS;
    if(s.grid[center.x][center.y]==Terrain::Water)radius=std::max(0,radius-Weapons::BLAST_WATER_RADIUS_REDUCTION);
    int d=dist(center,target);
    if(d>radius||s.is_blocked_by_wall(center,target))return 0;
    return d==0?Weapons::EXPLOSION_CENTER_DAMAGE:d==1?Weapons::EXPLOSION_MID_DAMAGE:Weapons::EXPLOSION_OUTER_DAMAGE;
}
double blastValue(const GameState& s,Position center,size_t idx){
    double v=humanValue(s,blastDamage(s,center,s.human.pos));
    for(size_t i=0;i<s.zombies.size();++i)if(s.zombies[i]->hp>0){
        int damage=blastDamage(s,center,s.zombies[i]->pos);
        v-=damage*(i==idx?Zombies::CLEVER_SELF_DAMAGE_COST:Zombies::CLEVER_FRIENDLY_DAMAGE_COST);
        if(i==idx&&damage>=s.zombies[i]->hp)return -Zombies::CLEVER_LETHAL_BONUS-Zombies::CLEVER_SELF_DAMAGE_COST*damage;
    }
    return v;
}
}
std::vector<Position> shotgunCells(const GameState& s,Position o,Position d){
    std::vector<Position> result;
    if(wall(s,at(o,d)))return result;
    auto add=[&](Position p){if(!wall(s,p)&&!s.is_blocked_by_wall(o,p))result.push_back(p);};
    if(d.x&&d.y){
        for(int x=0;x<=Weapons::SHOTGUN_RANGE;++x)for(int y=0;y<=Weapons::SHOTGUN_RANGE-x;++y)
            add({o.x+d.x*(1+x),o.y+d.y*(1+y)});
    }else{
        for(int step=1;step<=Weapons::SHOTGUN_RANGE;++step)
            for(int spread=1-step;spread<step;++spread)
                add({o.x+d.x*step-d.y*spread,o.y+d.y*step+d.x*spread});
    }
    return result;
}
CleverAction chooseCleverAction(GameState& s,size_t idx){
    CleverAction best;
    if(idx>=s.zombies.size()||s.human.hp<=0)return best;
    const auto& z=*s.zombies[idx];
    if(z.hp<=0||z.type!=ZombieType::Clever||z.is_frozen||z.is_paralyzed||!z.hasWeaponAmmo())return best;
    const Position o=z.pos,h=s.human.pos;
    const int range=dist(o,h);
    s.scent_field.refresh(s.grid,s.width,s.height,h);
    // Human bearing/range is inferred from scent, as in the original aiming
    // model. Require a detectable local concentration before using weapons.
    // Ballistic geometry is checked conservatively; no global route planning.
    if(s.scent_field.at(o)<Zombies::CLEVER_MIN_SCENT)return best;
    int melee=0;
    if(range==1&&s.grid[o.x][o.y]!=Terrain::Water)
        melee=std::abs(o.x-h.x)+std::abs(o.y-h.y)==1?Zombies::BITE_DAMAGE:Zombies::SCRATCH_DAMAGE;
    // A guaranteed lethal bite/scratch costs no ammunition.
    if(melee>=s.human.hp)return best;
    best.score=Zombies::CLEVER_MIN_WEAPON_SCORE+(melee?Zombies::CLEVER_MELEE_RESERVE:0.);
    auto offer=[&](CleverWeapon w,Position d,double v,Position tile=Position{}){
        if(v>best.score)best={w,d,tile,v};
    };
    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){
        if(!dx&&!dy)continue;
        Position d{dx,dy};
        if(z.pistol_ammo>0){
            for(int step=1;step<=Weapons::PISTOL_RANGE;++step){
                auto p=at(o,d,step);if(wall(s,p))break;
                if(mine(s,p)){offer(CleverWeapon::Pistol,d,blastValue(s,p,idx));break;}
                if(ally(s,p,idx))break;
                if(p==h){
                    double chance=std::exp(-double(step-1)/Weapons::PISTOL_ACCURACY_LAMBDA);
                    offer(CleverWeapon::Pistol,d,chance*humanValue(s,Weapons::PISTOL_DAMAGE));break;
                }
            }
        }
        if(z.shotgun_ammo>0){
            auto cells=shotgunCells(s,o,d);
            double score=0;bool hits=false;
            for(auto p:cells){
                if(p==h){
                    hits=true;
                    int damage=Weapons::SHOTGUN_DAMAGE;
                    auto push=at(h,d);
                    // Match the Clever shotgun's current collision rules.
                    if(inside(s,push)&&(wall(s,push)||ally(s,push,idx)||push==o))
                        damage+=Weapons::SHOTGUN_KNOCKBACK_DAMAGE;
                    score+=humanValue(s,damage);
                    // Do not push an adjacent Human away simply for a small hit.
                    score+=melee? -Zombies::CLEVER_MELEE_RESERVE:Zombies::CLEVER_KNOCKBACK_BONUS;
                }
                if(ally(s,p,idx))score-=Zombies::CLEVER_FRIENDLY_DAMAGE_COST*Weapons::SHOTGUN_DAMAGE;
                if(mine(s,p))score+=blastValue(s,p,idx);
            }
            if(hits||score>0)offer(CleverWeapon::Shotgun,d,score);
        }
        if(z.grenades>0){
            double score=0;int samples=0,fatal=0;bool dangerous=false;
            for(int length=Weapons::GRENADE_MIN_STEPS;length<=Weapons::GRENADE_MAX_STEPS;++length){
                Position land=o;
                for(int k=1;k<=length;++k){auto p=at(o,d,k);if(!inside(s,p))break;if(!wall(s,p))land=p;}
                if(land==o){dangerous=true;break;}
                if(blastDamage(s,land,o)>=z.hp)++fatal;
                score+=blastValue(s,land,idx);++samples;
            }
            if(!dangerous&&samples&&double(fatal)/samples<=Zombies::CLEVER_MAX_FATAL_THROW_RISK)offer(CleverWeapon::Grenade,d,score/samples*Zombies::CLEVER_DELAYED_BLAST_WEIGHT);
        }
        if(z.molotovs>0&&!s.human.is_frozen){
            double score=0;int samples=0;
            for(int length=Weapons::MOLOTOV_MIN_STEPS;length<=Weapons::MOLOTOV_MAX_STEPS;++length){
                Position land=o;double v=0;
                for(int k=1;k<=length;++k){
                    auto p=at(o,d,k);if(!inside(s,p))break;
                    if(!wall(s,p))land=p;
                    if(p==h){land=p;v=humanValue(s,Weapons::MOLOTOV_IMPACT_DAMAGE);
                        auto t=s.grid[p.x][p.y];if(t!=Terrain::Water&&t!=Terrain::Ice&&!s.human.is_burning)v+=Zombies::CLEVER_BURN_BONUS;break;}
                    if(ally(s,p,idx)){land=p;v=-Zombies::CLEVER_FRIENDLY_DAMAGE_COST*Weapons::MOLOTOV_IMPACT_DAMAGE;break;}
                }
                if(land==o)v-=Zombies::CLEVER_SELF_DAMAGE_COST;
                score+=v;++samples;
            }
            if(samples)offer(CleverWeapon::Molotov,d,score/samples);
        }
        if(z.warp_ammo>0&&z.hp>Weapons::WARP_RIFT_DAMAGE){
            Position end=o;
            for(int k=1;;++k){auto p=at(o,d,k);if(wall(s,p))break;end=p;}
            if(end==h&&end!=o)offer(CleverWeapon::Warp,d,humanValue(s,Weapons::WARP_RIFT_DAMAGE)-
                Zombies::CLEVER_SELF_DAMAGE_COST*Weapons::WARP_RIFT_DAMAGE);
        }
    }
    // Mine a likely approach tile when the Human is close but not in melee
    // range. Never plant under oneself, in fire, or behind the scent source.
    if(z.mines>0&&range==Zombies::CLEVER_MINE_TARGET_DISTANCE&&best.weapon==CleverWeapon::None){
        for(auto p:s.get_valid_mine_cells(o)){
            if(p==o||s.grid[p.x][p.y]==Terrain::Fire||dist(p,h)>=range)continue;
            // Do not mine a tile where an immediate explosion would be lethal
            // if the Human approaches. Prefer a flank that shields the placer.
            if(blastDamage(s,p,o)>=z.hp)continue;
            const double alignment=1./(1.+std::hypot(double(p.x-h.x),double(p.y-h.y)));
            offer(CleverWeapon::Mine,{p.x-o.x,p.y-o.y},Zombies::CLEVER_MINE_APPROACH_SCORE+
                Zombies::CLEVER_MINE_DIRECT_BONUS*alignment,p);
        }
    }
    return best;
}
}
