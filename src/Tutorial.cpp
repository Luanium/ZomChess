#include "Tutorial.h"
#include <array>
#include <algorithm>

namespace tutorial {
namespace {
constexpr std::array<LessonInfo,static_cast<int>(Lesson::Count)> lessons{{
    {"01 / The last Human","The infected cannot see you. They hunt by scent. You are a survivor in a turn-based quarantine sector.",
     "Select Move and enter the marked water tile.","Dirt costs 1 stamina; water costs 2. HP reaching zero or running out of turns means defeat."},
    {"02 / Scavenge","Fallen infected leave unidentified supply crates. Some contain useful resources.",
     "Move onto the marked supply crate to recover HP.","This training crate contains a health potion. In real battles, loot is random."},
    {"03 / Close combat","Bites hit orthogonally; scratches hit diagonally. A Corruptor can multiply from nearby loot.",
     "Select Knife and stab the adjacent Corruptor.","Knife costs 1 stamina and no ammunition. Use the actual target tile."},
    {"04 / Ranged weapons","Pistols can miss; shotgun fire strikes a short line and can break walls.",
     "Fire both Pistol and Shotgun toward the marked direction.","Select a weapon, then click one adjacent directional tile. Ammo and stamina are consumed."},
    {"05 / Demolition","Grenades explode at the start of your next turn. Molotovs ignite terrain; mines trigger on contact.",
     "Place a Mine, throw a Grenade and Molotov, then End Turn.","Throw distance is random. Stay clear of blasts and flames. Training supplies reset on Retry."},
    {"06 / Frozen","Ice can trap or slide actors. Water slows movement and limits attacks.",
     "Use Ice Pick to free yourself; then leave the water tile.","Breaking ice costs 2 stamina while frozen. Select Move to escape."},
    {"07 / Ice collision","Entering two or more consecutive ice tiles may cause a slide. A wall, map edge or actor can stop it.",
     "Move right onto the marked ice. Slide into the wall and observe your turn end.","A slide is random. If you stop on the first tile, step left and try again. Collision costs the rest of your turn, not HP."},
    {"08 / The rift","Warp Bolt swaps two tiles and their contents. Rift damage is applied after the animation.",
     "Fire Warp Bolt to the right, and wait for the rift to close.","Never fire directly into a wall: a collapsed rift kills the Human."},
    {"09 / Follow the scent","Walls weaken scent diffusion. Longer barriers shield you better; infected learn from collisions.",
     "End Turn twice and watch the zombie navigate the wall.","The gold overlay shows scent strength for training only. Try moving to change the scent source."},
    {"10 / Environment","Weather can change terrain and combat: rain, wind, lightning, heat, dark clouds and blizzards.",
     "End Turn and observe a guaranteed rain event.","Rain can extinguish fire and transform terrain. Outside training, weather is probabilistic."},
    {"11 / Decoy","Bait emits twice your scent and persists until eaten or destroyed. Clever infected throw collected bait immediately.",
     "Throw a Bait in any direction and wait for it to land.","Costs 1 stamina. Range is random, 1-6 tiles. Use decoys to divert the horde."},
    {"12 / Reflex defense","Reflex Stab automatically strikes a newly approaching zombie before its attack if you have stamina.",
     "Enable Reflex, then End Turn with stamina remaining.","Each automatic strike costs 1 stamina. Already adjacent enemies do not trigger it."},
    {"13 / Air support","Airstrike targets a 5x5 area automatically and arrives at an uncertain phase boundary.",
     "Call Airstrike, then End Turn until the bomb lands.","Costs 1 stamina; cooldown 5 turns. Wind shifts the bomb two tiles; darkness obscures targeting. Friendly fire is possible."},
    {"14 / Field exercise","Clever uses gear; Fast moves twice; Exploder detonates; Vampire heals; Sick spreads disease; Corruptor clones.",
     "Survive two full turns or eliminate every infected.","Use any tools. Forecasts can be wrong. Battle History reviews events; Export .zom saves a stable Human turn."}
}};
constexpr Position home{5,7};
bool settled(const GameState& s){
    return s.active_fx.type==FXType::None&&s.attack_animations.empty()&&s.explosion_queue.empty()&&
           !s.ice_slide_animation.active&&s.wind_push_animations.empty()&&s.bait_flights.empty()&&s.airstrike_flyover_remaining<=0;
}
}

const LessonInfo& info(Lesson lesson){return lessons.at(static_cast<size_t>(lesson));}

void Session::start(GameState& s,bool survival){
    savedConfig=s.active_config;savedRng=s.rng;savedSurvival=survival;active=true;
    load(s,Lesson::Move);
}

void Session::load(GameState& s,Lesson next){
    lesson=next;complete=false;
    GameConfig c;
    c.map_width=c.map_height=15;c.human_hp=12;c.initial_stamina=10;c.fixed_stamina=true;
    c.pistol_ammo=c.shotgun_ammo=c.grenades=c.mines=c.molotovs=c.warp_charges=0;
    c.turn_limit=30;c.spawn_shield=false;c.custom_map_mode=true;c.custom_human_pos_set=true;
    c.enable_environment=false;c.custom_human_pos=home;
    c.custom_grid.assign(15,std::vector<Terrain>(15,Terrain::Dirt));
    c.custom_zombie_spawns={{{13,13},ZombieType::Clever}};
    auto spawn=[&](Position p,ZombieType type){c.custom_zombie_spawns.push_back({p,type});};
    // A distant practice infected keeps the board live in non-combat lessons.
    switch(lesson){
        case Lesson::Move:c.custom_grid[6][7]=Terrain::Water;break;
        case Lesson::Loot:break;
        case Lesson::Knife:c.custom_zombie_spawns.clear();spawn({6,7},ZombieType::Corruptor);break;
        case Lesson::Guns:
            c.pistol_ammo=3;c.shotgun_ammo=3;c.custom_grid[8][7]=Terrain::Wall;spawn({7,7},ZombieType::Vampire);break;
        case Lesson::Explosives:
            c.grenades=c.molotovs=c.mines=2;spawn({12,7},ZombieType::Fast);break;
        case Lesson::Ice:c.custom_grid[5][7]=Terrain::Ice;break;
        case Lesson::IceSlide:c.custom_grid[6][7]=c.custom_grid[7][7]=Terrain::Ice;c.custom_grid[8][7]=Terrain::Wall;break;
        case Lesson::Warp:c.warp_charges=1;break;
        case Lesson::Scent:
            c.custom_zombie_spawns={{{10,7},ZombieType::Clever}};
            for(int y=3;y<=11;++y)c.custom_grid[8][y]=Terrain::Wall;
            break;
        case Lesson::Weather:
            c.enable_environment=true;
            c.env_prob_clear=c.env_prob_wind=c.env_prob_clouds=c.env_prob_lightning=c.env_prob_heatwave=c.env_prob_blizzard=0;
            c.env_prob_rain=100;c.custom_grid[6][7]=Terrain::Fire;break;
        case Lesson::Bait:c.bait=2;break;
        case Lesson::Reflex:c.custom_zombie_spawns={{{7,7},ZombieType::Clever},{{13,13},ZombieType::Clever}};break;
        case Lesson::Airstrike:c.human_hp=20;spawn({11,11},ZombieType::Vampire);spawn({12,11},ZombieType::Vampire);break;
        case Lesson::Finish:
            c.bait=2;c.pistol_ammo=6;c.shotgun_ammo=4;c.grenades=2;c.molotovs=2;c.mines=2;c.warp_charges=2;
            c.custom_zombie_spawns.clear();
            spawn({10,4},ZombieType::Clever);spawn({12,7},ZombieType::Fast);
            spawn({10,10},ZombieType::Exploding);spawn({3,12},ZombieType::Vampire);
            spawn({3,2},ZombieType::Sick);spawn({12,12},ZombieType::Corruptor);
            c.custom_grid[8][7]=Terrain::Wall;c.custom_grid[8][8]=Terrain::Wall;
            c.custom_grid[5][8]=Terrain::Water;c.custom_grid[6][8]=Terrain::Ice;
            c.custom_grid[7][6]=Terrain::Forest;c.enable_environment=true;break;
        default:break;
    }
    s.active_config=std::move(c);
    s.rng.seed(731u+static_cast<unsigned>(lesson));
    s.init_game();s.current_scene=GameScene::Playing;
    s.human_sick_stamina_penalty=false;
    if(lesson==Lesson::Loot){s.human.hp=8;s.loot_drops.push_back({{6,7},LootType::HealthPotion,0});}
    if(lesson==Lesson::Ice)s.human.is_frozen=true;
    if(lesson==Lesson::Reflex)s.reflex_enabled=false;
    if(lesson==Lesson::Weather)s.fire_cells.push_back({{6,7},3});
    s.add_log("[TRAINING] "+std::string(info(lesson).objective));
}
bool Session::objectiveMet(const GameState& s) const {
    if(s.human.hp<=0||s.game_over||!settled(s))return false;
    switch(lesson){
        case Lesson::Move:return s.human.pos==Position{6,7};
        case Lesson::Loot:return s.human.hp>=9&&s.loot_drops.empty();
        case Lesson::Knife:return s.game_won;
        case Lesson::Guns:return s.human.pistol_ammo<3&&s.human.shotgun_ammo<3;
        case Lesson::Explosives:return s.human.grenades<2&&s.human.molotovs<2&&s.human.mines<2&&s.current_turn>=2&&s.phase==TurnPhase::HumanTurn;
        case Lesson::Ice:return !s.human.is_frozen&&s.grid[5][7]==Terrain::Water&&s.human.pos!=home;
        case Lesson::IceSlide:return s.human.pos==Position{7,7}&&s.current_turn>=2&&s.phase==TurnPhase::HumanTurn&&std::any_of(s.logs.begin(),s.logs.end(),[](const auto& log){return log.text.find("Human slammed into an obstacle")!=std::string::npos||log.text.find("Human truot vao vat can")!=std::string::npos;});
        case Lesson::Warp:return s.human.warp_ammo==0&&s.human.pos==Position{14,7};
        case Lesson::Scent:return s.current_turn>=3&&s.phase==TurnPhase::HumanTurn;
        case Lesson::Weather:return s.current_turn>=2&&s.phase==TurnPhase::HumanTurn;
        case Lesson::Bait:return s.human.bait<2&&!s.baits.empty();
        case Lesson::Reflex:return s.reflex_enabled&&s.current_turn>=2&&s.phase==TurnPhase::HumanTurn;
        case Lesson::Airstrike:return s.airstrike_calls>0&&s.airstrike_boundary<0&&!s.airstrike_impact_pending;
        case Lesson::Finish:return s.game_won||(s.current_turn>=3&&s.phase==TurnPhase::HumanTurn);
        default:return false;
    }
}
void Session::update(const GameState& s){if(active&&!complete)complete=objectiveMet(s);}
void Session::stop(GameState& s){
    s.active_config=std::move(savedConfig);s.rng=savedRng;
    s.current_scene=GameScene::MainMenu;active=false;complete=false;
}
}
