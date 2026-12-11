#include "BalanceBot.h"
#include "GameState.h"
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <vector>

namespace {
using namespace GameConstants;
constexpr const char* difficulties[]={"easy","normal","hard","nightmare","unfair"};
enum class Action { Move,Knife,Pistol,Shotgun,Grenade,Molotov,Mine,Warp,IcePick,EndTurn,Count };
constexpr size_t Actions=static_cast<size_t>(Action::Count);
constexpr const char* actionNames[]={"move","knife","pistol","shotgun","grenade","molotov","mine","warp","ice_pick","end_turn"};
struct Choice {Action action=Action::EndTurn;Position target{};double score=0;};
struct Record {
    unsigned seed=0;int difficulty=0,turn=0,hp=0,spawned=0,kills=0;
    int forecasts=0,correct=0;
    std::array<int,Actions> actions{};
    const char* result="aborted";
};
int dist(Position a,Position b){return std::max(std::abs(a.x-b.x),std::abs(a.y-b.y));}
bool inside(const GameState& s,Position p){return p.x>=0&&p.y>=0&&p.x<s.width&&p.y<s.height;}
bool occupied(const GameState& s,Position p){
    return std::any_of(s.zombies.begin(),s.zombies.end(),[&](const auto& z){return z->hp>0&&z->pos==p;});
}
bool walkable(const GameState& s,Position p){
    return inside(s,p)&&s.grid[p.x][p.y]!=Terrain::Wall&&!occupied(s,p);
}
bool visible(const GameState& s,Position p){
    if(!s.dark_cloud_active||p==s.human.pos)return true;
    for(const auto& z:s.zombies)if(z->hp>0&&z->is_burning&&z->pos==p)return true;
    if(s.human.is_burning&&s.human.pos==p)return true;
    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){
        Position q{p.x+dx,p.y+dy};if(inside(s,q)&&s.grid[q.x][q.y]==Terrain::Fire)return true;
    }
    return false;
}
double danger(const GameState& s,Position p){
    double risk=0;
    for(const auto& z:s.zombies)if(z->hp>0&&visible(s,z->pos)){
        int d=dist(p,z->pos);
        const double reach=Bot::RISK_RADIUS+(z->type==ZombieType::Fast?Bot::FAST_EXTRA_REACH:0);
        if(d<=reach)risk+=(reach+1-d)*(z->type==ZombieType::Exploding?Bot::EXPLODER_RISK_MULTIPLIER:1.);
    }
    if(s.grid[p.x][p.y]==Terrain::Fire)risk+=Bot::FIRE_PENALTY;
    if(s.grid[p.x][p.y]==Terrain::Ice)risk+=Bot::ICE_PENALTY;
    if(s.mine_grid[p.x][p.y]&&!s.mine_deactivated[p.x][p.y])risk+=Bot::ACTIVE_MINE_RISK;
    for(const auto& g:s.active_grenades)if(g.active&&!g.frozen_under_ice&&dist(p,g.pos)<=Weapons::GRENADE_HUMAN_RADIUS)risk+=Bot::LIVE_GRENADE_RISK;
    // Forecast, not the hidden actual event, informs positioning.
    if(s.forecast_weather==4 && s.grid[p.x][p.y]==Terrain::Water)risk+=Bot::LIGHTNING_WATER_RISK;
    if(s.forecast_weather==6 && s.grid[p.x][p.y]==Terrain::Water)risk+=Bot::BLIZZARD_WATER_RISK;
    return risk;
}
InputMode inputFor(Action a){
    switch(a){
        case Action::Knife:return InputMode::TargetKnife;
        case Action::Pistol:return InputMode::TargetPistol;
        case Action::Shotgun:return InputMode::TargetShotgun;
        case Action::Grenade:return InputMode::TargetGrenade;
        case Action::Molotov:return InputMode::TargetMolotov;
        case Action::Mine:return InputMode::TargetMine;
        case Action::Warp:return InputMode::TargetWarpBolt;
        default:return InputMode::MoveMode;
    }
}
Choice choose(const GameState& s,const std::vector<int>& visits){
    const auto h=s.human.pos;Choice best{Action::EndTurn,h,0};
    auto offer=[&](Action action,Position target,double score){
        if(action!=Action::EndTurn&&action!=Action::IcePick&&s.human.stamina<s.action_cost(inputFor(action)))return;
        if(score>best.score)best={action,target,score};
    };
    if(s.human.is_paralyzed||s.human.stamina<=0)return best;
    if(s.grid[h.x][h.y]==Terrain::Ice && s.human.stamina >= (s.human.is_frozen?Weapons::ICE_PICK_STAMINA_COST_FROZEN:Weapons::ICE_PICK_STAMINA_COST_NORMAL))
        offer(Action::IcePick,h,s.human.is_frozen?Bot::FROZEN_ESCAPE_SCORE:Bot::ICE_PICK_SCORE);
    const double currentRisk=danger(s,h);
    int closest=999;
    for(const auto& z:s.zombies)if(z->hp>0&&visible(s,z->pos))closest=std::min(closest,dist(h,z->pos));
    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){
        if(!dx&&!dy)continue;
        Position p{h.x+dx,h.y+dy};if(!inside(s,p))continue;
        for(const auto& z:s.zombies)if(z->hp>0&&z->pos==p&&visible(s,p))
            offer(Action::Knife,p,Bot::KNIFE_SCORE+(z->hp<=Weapons::KNIFE_DAMAGE?Bot::KNIFE_KILL_BONUS:0)-(z->type==ZombieType::Exploding&&z->hp<=Weapons::KNIFE_DAMAGE?Bot::KNIFE_EXPLODER_PENALTY:0));
        if(!s.human.is_frozen&&walkable(s,p)){
            const int cost=s.grid[p.x][p.y]==Terrain::Water?TerrainPenalties::WATER_MOVEMENT_COST:TerrainPenalties::LAND_MOVEMENT_COST;
            if(s.human.stamina>=cost){
                int near=999;for(const auto& z:s.zombies)if(z->hp>0&&visible(s,z->pos))near=std::min(near,dist(p,z->pos));
                double score=(currentRisk-danger(s,p))*Bot::RISK_WEIGHT+((closest>2)?(closest-near)*Bot::APPROACH_SCORE:0)-visits[p.x*s.height+p.y]*Bot::VISIT_PENALTY;
                for(const auto& loot:s.loot_drops)if(!loot.frozen_under_ice&&visible(s,loot.pos)){
                    // The contents of mystery crates are deliberately not read.
                    score+=(dist(h,loot.pos)-dist(p,loot.pos))*Bot::LOOT_WEIGHT/(1+dist(p,loot.pos));
                    if(p==loot.pos)score+=Bot::PICKUP_SCORE;
                }
                if(s.human.is_burning&&s.grid[p.x][p.y]==Terrain::Water)score+=Bot::EXTINGUISH_SCORE;
                offer(Action::Move,p,score);
            }
        }
        int first=0,shotCount=0;double shotValue=0;
        for(int step=1;step<=Weapons::PISTOL_RANGE;++step){
            Position q{h.x+dx*step,h.y+dy*step};
            if(!inside(s,q)||s.grid[q.x][q.y]==Terrain::Wall||s.mine_grid[q.x][q.y])break;
            if(visible(s,q)&&occupied(s,q)){if(!first)first=step;if(step<=Weapons::SHOTGUN_RANGE){++shotCount;shotValue+=Bot::SHOTGUN_TARGET_SCORE;}}
        }
        if(first&&s.human.pistol_ammo>0)offer(Action::Pistol,p,Bot::PISTOL_SCORE*std::exp(-double(first-1)/Weapons::PISTOL_ACCURACY_LAMBDA));
        // Estimate shotgun cone separately, using visible targets.
        for(const auto& z:s.zombies)if(z->hp>0&&visible(s,z->pos)){
            int x=z->pos.x-h.x,y=z->pos.y-h.y;
            int forward=x*dx+y*dy;
            if(forward>0&&dist(h,z->pos)<=Weapons::SHOTGUN_RANGE && !s.is_blocked_by_wall(h,z->pos) &&
                std::abs(x*dy-y*dx)<=1)shotValue+=Bot::SHOTGUN_CONE_SCORE;
        }
        if(s.human.shotgun_ammo>0&&shotValue>0&&s.grid[p.x][p.y]!=Terrain::Wall)offer(Action::Shotgun,p,Bot::SHOTGUN_BASE_SCORE+shotValue);
        // Throw decisions average possible landing cells, never sample the game RNG.
        double grenade=0,molotov=0;int outcomes=0;
        for(int steps=Weapons::GRENADE_MIN_STEPS;steps<=Weapons::GRENADE_MAX_STEPS;++steps){
            Position land=h;bool hit=false;
            for(int k=1;k<=steps;++k){
                Position q{h.x+dx*k,h.y+dy*k};if(!inside(s,q))break;
                if(s.grid[q.x][q.y]!=Terrain::Wall)land=q;
                if(visible(s,q)&&occupied(s,q))hit=true;
            }
            double value=dist(h,land)<=Weapons::GRENADE_HUMAN_RADIUS?-Bot::THROW_SELF_RISK:0;
            for(const auto& z:s.zombies)if(z->hp>0&&visible(s,z->pos)&&dist(land,z->pos)<=Weapons::GRENADE_HUMAN_RADIUS)value+=Bot::GRENADE_TARGET_SCORE;
            grenade+=value;molotov+=hit?Bot::MOLOTOV_TARGET_SCORE:dist(h,land)<2?-Bot::THROW_SELF_RISK:0;++outcomes;
        }
        if(outcomes&&s.human.grenades>0)offer(Action::Grenade,p,grenade/outcomes);
        if(outcomes&&s.human.molotovs>0)offer(Action::Molotov,p,molotov/outcomes);
        if(s.human.warp_ammo>0&&currentRisk>Bot::WARP_RISK_THRESHOLD&&s.human.hp>Weapons::WARP_RIFT_DAMAGE){
            Position end=h;for(int k=1;;++k){Position q{h.x+dx*k,h.y+dy*k};if(!inside(s,q)||s.grid[q.x][q.y]==Terrain::Wall)break;end=q;}
            if(end!=h)offer(Action::Warp,p,(currentRisk-danger(s,end))*Bot::WARP_RISK_WEIGHT-Bot::WARP_COST_SCORE);
        }
    }
    if(s.human.mines>0)for(auto p:s.get_valid_mine_cells(h)){
        if(p==h||s.grid[p.x][p.y]==Terrain::Fire)continue;
        for(const auto& z:s.zombies)if(z->hp>0&&visible(s,z->pos)&&dist(p,z->pos)==1&&dist(h,z->pos)>1)
            offer(Action::Mine,p,s.human.stamina>=Bot::MINE_MIN_STAMINA?Bot::MINE_SCORE:-1);
    }
    // Explore toward unvisited cells if no profitable action is available and
    // no imminent enemy or blast is present. Avoid pointless local oscillation.
    if(best.action==Action::EndTurn&&closest>3&&!s.human.is_frozen)
        for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){
            Position p{h.x+dx,h.y+dy};
            if((dx||dy)&&walkable(s,p)&&visits[p.x*s.height+p.y]==0&&danger(s,p)<Bot::EXPLORE_MAX_RISK&&
               s.human.stamina>=(s.grid[p.x][p.y]==Terrain::Water?TerrainPenalties::WATER_MOVEMENT_COST:TerrainPenalties::LAND_MOVEMENT_COST))
                offer(Action::Move,p,Bot::EXPLORE_SCORE);
        }
    return best;
}
Record play(int difficulty,unsigned seed){
    GameState s;s.rng.seed(seed);s.apply_quick_difficulty(difficulty);s.init_game();s.current_scene=GameScene::Playing;
    Record r;r.difficulty=difficulty;r.seed=seed;r.spawned=int(s.zombies.size());
    std::vector<int> visits(s.width*s.height);
    int seenTurn=s.current_turn;int previousForecast=s.forecast_weather;int previousEnvironmentTurn=s.current_turn;
    auto observe=[&]{
        if(s.phase==TurnPhase::HumanTurn&&s.current_turn!=seenTurn){
            if(previousForecast>=0&&previousEnvironmentTurn==seenTurn){
                const char* names[]={"Clear skies","Windstorm","Heavy rain","Dark clouds","Lightning","Heatwave","Blizzard"};
                ++r.forecasts;r.correct+=s.last_environment_event==names[previousForecast];
            }
            seenTurn=s.current_turn;previousForecast=s.forecast_weather;previousEnvironmentTurn=seenTurn;
            std::fill(visits.begin(),visits.end(),0);
        }
    };
    int total=0;
    for(;total<Bot::MAX_ACTIONS&&!s.game_over&&!s.game_won;++total){
        int frames=0;
        while(!s.game_over&&!s.game_won&&(s.phase!=TurnPhase::HumanTurn||s.active_fx.type!=FXType::None||
            !s.explosion_queue.empty()||!s.attack_animations.empty()||s.ice_slide_animation.active||!s.wind_push_animations.empty())){
            s.advance_frame(Bot::FRAME_STEP);observe();
            if(++frames>Bot::MAX_SETTLE_FRAMES)break;
        }
        if(frames>Bot::MAX_SETTLE_FRAMES||s.game_over||s.game_won)break;
        observe();++visits[s.human.pos.x*s.height+s.human.pos.y];
        auto c=choose(s,visits);bool acted=false;
        if(c.action==Action::IcePick){s.use_ice_pick();acted=true;}
        else if(c.action!=Action::EndTurn){
            s.input_mode=inputFor(c.action);
            acted=s.handle_board_click(c.target.x,c.target.y,Presentation::CELL_SIZE,Presentation::BOARD_OFFSET);
        }
        if(!acted){c.action=Action::EndTurn;s.end_turn_with_banner();}
        ++r.actions[static_cast<size_t>(c.action)];
        s.check_victory_conditions();
    }
    // Resolve queued end-of-match blasts before recording final HP.
    for(int i=0;i<Bot::MAX_SETTLE_FRAMES&&(!s.explosion_queue.empty()||s.active_fx.type!=FXType::None);++i)s.advance_frame(Bot::FRAME_STEP);
    r.turn=s.current_turn;r.hp=s.human.hp;r.kills=int(std::count_if(s.zombies.begin(),s.zombies.end(),[](const auto& z){return z->hp<=0;}));
    r.result=s.game_over?(s.human.hp<=0?"death":"timeout"):s.game_won?"win":"aborted";
    return r;
}
template<class T>bool parse(const char* arg,T& out){
    std::string_view s(arg);auto [p,ec]=std::from_chars(s.data(),s.data()+s.size(),out);
    return ec==std::errc{}&&p==s.data()+s.size();
}
void header(std::ostream& out){
    out<<"difficulty,seed,result,turn,hp,initial_zombies,kills,forecast_count,forecast_correct";
    for(auto name:actionNames)out<<','<<name;out<<'\n';
}
void csvRow(std::ostream& out,const Record& r){
    out<<difficulties[r.difficulty]<<','<<r.seed<<','<<r.result<<','<<r.turn<<','<<r.hp<<','<<r.spawned<<','<<r.kills<<','<<r.forecasts<<','<<r.correct;
    for(int n:r.actions)out<<','<<n;out<<'\n';
}
}
int runBalanceBot(int argc,char** argv){
    int games=Bot::DEFAULT_GAMES;unsigned seed=Bot::DEFAULT_SEED;std::string mode="all";
    if((argc>2&&!parse(argv[2],games))||(argc>3&&!parse(argv[3],seed))||games<1||argc>6){
        std::cerr<<"Usage: ZomChess --bot [games-per-difficulty] [seed] [easy|normal|hard|nightmare|unfair|all] [csv-path]\n";return 2;
    }
    if(argc>4)mode=argv[4];int selected=-1;
    if(mode=="medium")mode="normal";
    for(int i=0;i<5;++i)if(mode==difficulties[i])selected=i;
    if(mode!="all"&&selected<0){std::cerr<<"Unknown difficulty\n";return 2;}
    const char* path=argc>5?argv[5]:"balance_results.csv";
    std::ofstream out(path);
    if(!out){std::cerr<<"Cannot open CSV: "<<path<<'\n';return 2;}
    AudioManager::getInstance().setSoundVolume(0); // no audio device/window in batch mode
    header(out);
    for(int d=0;d<5;++d){
        if(selected>=0&&selected!=d)continue;
        int wins=0,deaths=0,timeouts=0,aborted=0;long long turns=0,hp=0,kills=0,forecasts=0,correct=0;
        std::array<long long,Actions> actionTotals{};
        for(int i=0;i<games;++i){
            auto r=play(d,seed+unsigned(i));csvRow(out,r);
            std::string_view result=r.result;
            wins+=result=="win";deaths+=result=="death";timeouts+=result=="timeout";aborted+=result=="aborted";
            turns+=r.turn;hp+=r.hp;kills+=r.kills;forecasts+=r.forecasts;correct+=r.correct;
            for(size_t a=0;a<Actions;++a)actionTotals[a]+=r.actions[a];
        }
        std::cout<<difficulties[d]<<": games="<<games<<" wins="<<wins<<" win_rate="<<100.*wins/games
            <<"% deaths="<<deaths<<" timeouts="<<timeouts<<" aborted="<<aborted<<" avg_turns="<<double(turns)/games
            <<" avg_hp="<<double(hp)/games<<" avg_kills="<<double(kills)/games<<" forecasts="<<forecasts;
        if(forecasts)std::cout<<" observed_accuracy="<<100.*correct/forecasts<<"%";
        std::cout<<"\n  actions:";for(size_t i=0;i<Actions;++i)std::cout<<' '<<actionNames[i]<<'='<<actionTotals[i];std::cout<<'\n';
    }
    out.flush();if(!out)return 2;
    std::cout<<"Per-match CSV: "<<path<<'\n';return 0;
}
