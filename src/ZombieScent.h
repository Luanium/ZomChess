#pragma once

#include "Types.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <random>
#include <unordered_map>
#include <unordered_set>

namespace ai {

// Each zombie knows only the direction/strength of the human's scent,
// its own trail, and walls it has physically encountered. No map-wide
// pathfinding or line-of-sight information is used.
struct ScentMemory {
    std::unordered_map<int, unsigned> visits;
    std::unordered_set<int> touchedWalls;
    Position scentAnchor{0,0};
    bool anchored=false;

    // Presentation cue; a collision is still an ordinary spent movement action.
    unsigned bumpSerial=0;
    Position bumpDirection{0,0};
};

inline double scentDistance(Position a, Position b) {
    return std::hypot(double(a.x-b.x), double(a.y-b.y));
}

// A steady-source, lossy diffusion approximation. Four-neighbour airflow
// avoids diagonal leaks through corners. Wall edges transmit only a small
// fraction of the open-air flux; diffusion can also travel around wall ends.
class ScentField {
    int width_=0,height_=0;
    Position source_{-1,-1};
    std::vector<unsigned char> walls_;
    std::vector<double> levels_;
    std::vector<Position> baitSources_;
public:
    void reset(){width_=height_=0;source_={-1,-1};walls_.clear();levels_.clear();}
    void refresh(const std::vector<std::vector<Terrain>>& grid,int width,int height,Position source,const std::vector<Position>& baits={}){
        if(width<=0||height<=0)return;
        const auto key=[height](int x,int y){return x*height+y;};
        bool changed=width!=width_||height!=height_||source!=source_||baits!=baitSources_;
        if(!changed){
            for(int x=0;x<width&&!changed;++x)for(int y=0;y<height;++y)
                if(walls_[key(x,y)]!=(grid[x][y]==Terrain::Wall)){changed=true;break;}
        }
        if(!changed)return;
        width_=width;height_=height;source_=source; baitSources_=baits;
        const auto n=static_cast<size_t>(width)*height;
        walls_.resize(n);levels_.assign(n,0);
        for(int x=0;x<width;++x)for(int y=0;y<height;++y)walls_[key(x,y)]=grid[x][y]==Terrain::Wall;
        if(source.x<0||source.y<0||source.x>=width||source.y>=height)return;
        const int origin=key(source.x,source.y);
        levels_[origin]=1;
        std::vector<double> next(n,0);
        constexpr double decay=GameConstants::Scent::DECAY,wallTransmission=GameConstants::Scent::WALL_TRANSMISSION;
        constexpr int dirs[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        // Fixed iteration count and deterministic arithmetic. No gameplay RNG.
        for(int step=0;step<GameConstants::Scent::DIFFUSION_BASE_ITERATIONS+GameConstants::Scent::DIFFUSION_ITERATIONS_PER_DIMENSION*(width+height);++step){
            for(int x=0;x<width;++x)for(int y=0;y<height;++y){
                const int k=key(x,y);
                if(std::find(baits.begin(),baits.end(),Position{x,y})!=baits.end()){next[k]=GameConstants::Weapons::BAIT_SCENT;continue;}
                if(k==origin){next[k]=1;continue;}
                double flux=0;
                for(const auto& d:dirs){
                    int nx=x+d[0],ny=y+d[1];
                    if(nx<0||ny<0||nx>=width||ny>=height)continue;
                    int j=key(nx,ny);
                    flux+=levels_[j]*((walls_[k]||walls_[j])?wallTransmission:1.);
                }
                next[k]=decay*flux/4;
            }
            levels_.swap(next);
        }
    }
    double at(Position p) const {
        if(p.x<0||p.y<0||p.x>=width_||p.y>=height_)return 0;
        return levels_[p.x*height_+p.y];
    }
};

// Occupancy and the existing water restriction are checked locally.
// A previously unknown wall is not filtered out before the zombie tries it.
template<class Occupied, class Generator>
Position followScent(ScentMemory& memory, Position here, Position source,
                     const std::vector<std::vector<Terrain>>& grid,
                     int width, int height, bool canEnterWater,
                     bool canAttackFromHere, Occupied occupied, Generator& rng, const ScentField* field=nullptr) {
    const auto key=[height](Position p){return p.x*height+p.y;};
    if(!memory.anchored ||
       std::max(std::abs(source.x-memory.scentAnchor.x),std::abs(source.y-memory.scentAnchor.y))>=GameConstants::Scent::RESET_DISTANCE){
        memory.visits.clear();
        memory.scentAnchor=source;
        memory.anchored=true;
    }
    auto& count=memory.visits[key(here)];
    if(count<std::numeric_limits<unsigned>::max())++count;
    // Once within reach, use the existing attack sequence rather than walking away.
    if(canAttackFromHere && source!=here && std::max(std::abs(source.x-here.x),std::abs(source.y-here.y))<=1)
        return here;

    std::array<Position,8> best{};
    size_t countBest=0;
    double bestScore=std::numeric_limits<double>::infinity();
    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){
        if(!dx&&!dy)continue;
        Position candidate{here.x+dx,here.y+dy};
        if(candidate.x<0||candidate.x>=width||candidate.y<0||candidate.y>=height||
           candidate==source||occupied(candidate))continue;
        const auto terrain=grid[candidate.x][candidate.y];
        if(!canEnterWater&&terrain==Terrain::Water)continue;
        const int id=key(candidate);
        if(memory.touchedWalls.contains(id)){
            if(terrain==Terrain::Wall)continue;
            // A wall that was destroyed becomes a locally discoverable route.
            memory.touchedWalls.erase(id);
        }
        const auto visit=memory.visits.find(id);
        const double visits=visit==memory.visits.end()?0.0:double(visit->second);
        // A stronger scent wins among equally explored cells. Increasing
        // visit penalties encourage exploration even when it means temporarily
        // moving toward a weaker concentration.
        // An unknown wall may be approached at the scent intensity on
        // its near face, but the zombie cannot enter it. All other moves
        // use local concentrations, not distance to the source.
        const double concentration=field?(terrain==Terrain::Wall?
            std::max(field->at(candidate),field->at(here)*GameConstants::Scent::WALL_FACE_SAMPLING):field->at(candidate)):0;
        const double scentCost=field?-std::log(std::max(concentration,1e-100)):scentDistance(candidate,source);
        const double score=scentCost+GameConstants::Scent::REVISIT_PENALTY*visits;
        if(score<bestScore-1e-8){
            bestScore=score;countBest=0;best[countBest++]=candidate;
        }else if(std::abs(score-bestScore)<=1e-8)best[countBest++]=candidate;
    }
    if(!countBest)return here;
    const auto next=best[countBest==1?0:std::uniform_int_distribution<size_t>(0,countBest-1)(rng)];
    if(grid[next.x][next.y]==Terrain::Wall){
        memory.touchedWalls.insert(key(next));
        memory.bumpDirection={next.x-here.x,next.y-here.y};
        ++memory.bumpSerial;
        return here;
    }
    return next;
}

} // namespace ai
