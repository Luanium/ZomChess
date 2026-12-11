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
    const Position o=z.pos;
    s.scent_field.refresh(s.grid,s.width,s.height,s.human.pos,s.baits);
    // Only the eight local scent samples are available to the aiming policy.
    std::vector<Position> dirs;
    std::vector<double> weights;
    double strongest=0;
    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){
        if(!dx&&!dy)continue;
        Position d{dx,dy};
        if(!inside(s,at(o,d)))continue;
        dirs.push_back(d);
        double level=s.scent_field.at(at(o,d));
        weights.push_back(level);
        strongest=std::max(strongest,level);
    }
    if(dirs.empty()||strongest<Zombies::CLEVER_MIN_SCENT)return best;
    // Broad directional uncertainty, including incorrect bearings.
    for(auto& w:weights)w=.18+std::sqrt(w/strongest);
    Position d=dirs[std::discrete_distribution<size_t>(weights.begin(),weights.end())(s.rng)];
    // Concentration is not a reliable distance measurement: walls and bait
    // distort it. Guess a broad distance independently of the actual Human.
    int guessedRange=std::uniform_int_distribution<int>(1,6)(s.rng);
    if(std::uniform_real_distribution<double>(0,1)(s.rng)>.55)return best;
    std::vector<CleverWeapon> choices;
    if(z.pistol_ammo>0)choices.push_back(CleverWeapon::Pistol);
    if(z.shotgun_ammo>0&&guessedRange<=4)choices.push_back(CleverWeapon::Shotgun);
    if(z.grenades>0&&guessedRange>=3)choices.push_back(CleverWeapon::Grenade);
    if(z.molotovs>0)choices.push_back(CleverWeapon::Molotov);
    if(z.warp_ammo>0&&z.hp>Weapons::WARP_RIFT_DAMAGE)choices.push_back(CleverWeapon::Warp);
    if(z.mines>0&&guessedRange<=3){
        auto cells=s.get_valid_mine_cells(o);
        Position p=at(o,d);
        if(std::find(cells.begin(),cells.end(),p)!=cells.end())choices.push_back(CleverWeapon::Mine);
    }
    if(choices.empty())return best;
    auto w=choices[std::uniform_int_distribution<size_t>(0,choices.size()-1)(s.rng)];
    return {w,d,at(o,d),1.0};
}
}
