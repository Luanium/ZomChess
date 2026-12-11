#include "GameState.h"
#ifndef ZOMCHESS_BASELINE
#include "Tutorial.h"
#include "CleverTactics.h"
#include <array>
#endif
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

#ifdef ZOMCHESS_BASELINE
void baseline_frame(GameState&, float, bool);
void baseline_end_turn(GameState&);
static void tick(GameState& state, float dt, bool paused = false) { baseline_frame(state, dt, paused); }
static void end_turn(GameState& state) { baseline_end_turn(state); }
#else
static void tick(GameState& state, float dt, bool paused = false) { state.advance_frame(dt, paused); }
static void end_turn(GameState& state) { state.end_turn_with_banner(); }
#endif

// Explicit assertions also execute in Release (-DNDEBUG).
static void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

static std::uint64_t hash_text(std::string_view text) {
    std::uint64_t h = 14695981039346656037ULL;
    for (unsigned char c : text) { h ^= c; h *= 1099511628211ULL; }
    return h;
}

static std::string snapshot(const GameState& s) {
    std::ostringstream o;
    o << std::hexfloat;
    auto values = [&](const auto&... v) { ((o << v << '|'), ...); };
    auto pos = [&](Position p) { values(p.x,p.y); };
    auto positions = [&](const auto& v) { values(v.size()); for (auto p : v) pos(p); };
    auto fx = [&](const VisualFX& f) {
        values(int(f.type),f.timer,f.max_duration,f.start_p.x,f.start_p.y,f.end_p.x,f.end_p.y,
               f.cx,f.cy,f.dx,f.dy,f.banner_text,f.overlay_intensity,f.lightning_seed);
        positions(f.blast_cells); positions(f.extinguished_cells); positions(f.lightning_strikes);
        values(f.lightning_seeds.size()); for (int seed : f.lightning_seeds) values(seed);
        pos(f.warp_origin_before); pos(f.warp_dest_before);
    };
    values(s.serialize_to_string(),s.width,s.height,s.turn_limit,s.current_turn,int(s.input_mode),s.game_over,s.game_won,
           int(s.phase),s.active_zombie_idx,s.active_zombie_substep,s.zombie_action_timer,s.zombie_phase_count,
           s.environment_action_timer,s.dark_cloud_active,s.blizzard_active,s.last_environment_event,s.human_sick_stamina_penalty);
    for (int x=0;x<s.width;++x) for(int y=0;y<s.height;++y)
        values(int(s.grid[x][y]),bool(s.mine_grid[x][y]),bool(s.mine_deactivated[x][y]));
    const auto& h=s.human;
    pos(h.pos); values(h.hp,h.stamina,h.pistol_ammo,h.shotgun_ammo,h.grenades,h.mines,h.molotovs,h.warp_ammo,h.is_burning,h.is_paralyzed,h.is_frozen);
    values(s.zombies.size());
    for (const auto& z : s.zombies) {
        pos(z->pos); values(z->hp,z->max_hp,z->name,int(z->type),z->getMovesPerTurn(),z->is_burning,z->is_paralyzed,
            z->is_frozen,z->loot_spawned,z->has_exploded,z->pending_attack,z->kill_counted,z->pistol_ammo,z->shotgun_ammo,
            z->grenades,z->molotovs,z->mines,z->warp_ammo,z->extra_turn);
    }
    values(s.loot_drops.size()); for (const auto& l:s.loot_drops) { pos(l.pos); values(int(l.type),l.blink_timer,l.frozen_under_ice); }
    values(s.fire_cells.size()); for (const auto& f:s.fire_cells) { pos(f.pos); values(f.duration); }
    values(s.active_grenades.size()); for (const auto& g:s.active_grenades) { pos(g.pos); values(g.active,g.turns_left,g.frozen_under_ice,g.thrown_by_human,g.owner_zombie_idx); }
    values(s.logs.size()); for (const auto& l:s.logs) values(l.text,l.color.x,l.color.y,l.color.z,l.color.w);
    fx(s.active_fx); fx(s.turn_banner_fx);
    values(s.attack_animations.size()); for (const auto& f:s.attack_animations) fx(f);
    values(s.floating_texts.size()); for (const auto& f:s.floating_texts) { pos(f.pos); values(f.amount,f.timer,f.max_duration); }
    values(s.wind_push_animations.size()); for (const auto& w:s.wind_push_animations) {
        values(w.is_human,w.zombie_idx,w.is_loot,w.loot_idx,w.is_grenade,w.grenade_idx,w.timer,w.duration); pos(w.from);pos(w.to);
    }
    const auto& ice=s.ice_slide_animation;
    values(ice.active,ice.is_human,ice.zombie_idx,ice.current_step,ice.step_timer,ice.step_duration);positions(ice.path);
    positions(s.pending_warp_damage_positions);
    values(s.terrain_transitions.size()); for(const auto& t:s.terrain_transitions) {pos(t.pos);values(int(t.from_terrain),int(t.to_terrain),t.timer,t.max_duration);}
    auto queue=s.explosion_queue; values(queue.size()); while(!queue.empty()) {auto e=queue.front();queue.pop();values(e.cx,e.cy,e.is_zombie_exploding);}
    values(s.kills_this_turn,s.multikill_banner,s.pending_multikill_banner,s.pending_multikill_count,s.multikill_banner_timer);
    o << s.rng;
    return o.str();
}

static void record(const std::string& name, const GameState& s) {
    std::cout << name << ' ' << std::hex << hash_text(snapshot(s)) << std::dec << '\n';
}

static void setup(GameState& s, unsigned seed, bool initialForecast=true) {
    s.rng.seed(seed);
    auto& c=s.active_config;
    c.map_width=15; c.map_height=15; c.human_hp=20; c.initial_stamina=10;
    c.pistol_ammo=20; c.shotgun_ammo=10; c.grenades=10; c.mines=10; c.molotovs=10; c.warp_charges=10;
    c.custom_map_mode=true; c.spawn_shield=false; c.custom_human_pos_set=true; c.custom_human_pos={7,7};
    c.custom_grid.assign(15,std::vector<Terrain>(15,Terrain::Dirt));
    for (int y=1;y<6;++y) { c.custom_grid[2][y]=Terrain::Water; c.custom_grid[3][y]=Terrain::Ice; }
    c.custom_grid[10][10]=Terrain::Forest; c.custom_grid[10][11]=Terrain::Forest; c.custom_grid[11][10]=Terrain::Wall;
    c.custom_zombie_spawns={{{8,7},ZombieType::Clever},{{9,7},ZombieType::Fast},{{10,7},ZombieType::Exploding},
        {{5,6},ZombieType::Vampire},{{6,10},ZombieType::Sick},{{12,12},ZombieType::Corruptor}};
    // Standalone legacy weapon/weather snapshots intentionally bypass the
    // initial forecast draw to isolate their pre-existing RNG-dependent rules.
    if(!initialForecast)c.enable_environment=false;
    s.init_game(); s.current_scene=GameScene::Playing;
    if(!initialForecast)c.enable_environment=true;
    require(s.zombies.size()==6, "custom zombie spawns");
    s.mine_grid[9][8]=true;
    s.loot_drops.push_back({{2,2},LootType::HealthPotion,0.0f});
    s.loot_drops.push_back({{10,10},LootType::Junk,0.0f});
    s.active_grenades.push_back({true,{2,3},2,false,true,0});
}

static void regression() {
    for (unsigned seed : {7u, 42u, 12345u}) {
        for (int difficulty=0;difficulty<4;++difficulty) {
            GameState s; s.rng.seed(seed); s.apply_quick_difficulty(difficulty); s.init_game();
            require(s.human.hp>0 && s.width>0 && s.height>0, "difficulty initialization");
            record("difficulty-"+std::to_string(seed)+"-"+std::to_string(difficulty),s);
        }
        for (int weather=0;weather<6;++weather) {
            GameState s; setup(s,seed,false);
            switch(weather) {
                case 0:s.apply_windstorm(1,0);break; case 1:s.apply_heavy_rain();break;
                case 2:s.apply_dark_clouds();break;case 3:s.apply_lightning_strike();break;
                case 4:s.apply_heatwave();break;case 5:s.apply_blizzard();break;
            }
            record("weather-"+std::to_string(seed)+"-"+std::to_string(weather),s);
            for (int i=0;i<16;++i) tick(s,0.25f);
            record("weather-ticks-"+std::to_string(seed)+"-"+std::to_string(weather),s);
        }
        for (auto mode : {InputMode::TargetKnife,InputMode::TargetPistol,InputMode::TargetShotgun,InputMode::TargetGrenade,
                          InputMode::TargetMolotov,InputMode::TargetWarpBolt,InputMode::TargetMine}) {
            GameState s;setup(s,seed,false);s.input_mode=mode;
            if (mode==InputMode::TargetWarpBolt) s.handle_warp_bolt(1,0);
            else if (mode==InputMode::TargetMine) s.handle_weapon_click(7,8,40.0f,20.0f);
            else s.handle_weapon_click(8,7,40.0f,20.0f);
            record("weapon-"+std::to_string(seed)+"-"+std::to_string(int(mode)),s);
            for(int i=0;i<32;++i) tick(s,0.25f);
            record("weapon-ticks-"+std::to_string(seed)+"-"+std::to_string(int(mode)),s);
        }
        GameState s;setup(s,seed,false);
        const auto text=s.serialize_to_string();
        GameState imported; imported.rng.seed(seed);
        require(imported.deserialize_from_string(text),"challenge deserialize");
        require(imported.serialize_to_string()==text,"challenge round trip");
        const auto info=imported.analyze_from_string(text);
        require(info.file_opened && info.version_match && info.missing_fields.empty(),"challenge analysis");
        record("import-"+std::to_string(seed),s);
        // Ice, fire, loot and mine interactions.
        s.grid[7][7]=Terrain::Ice;s.human.is_frozen=true;s.loot_drops.push_back({{7,7},LootType::HealthPotion,0.0f,true});
        s.use_ice_pick();require(!s.human.is_frozen && s.grid[7][7]==Terrain::Water,"ice pick");
        s.set_cell_on_fire(10,10); s.check_loot_on_fire();s.check_fire_interactions();
        s.queue_explosion(9,8);
        for(int i=0;i<24;++i)tick(s,0.25f);
        record("hazards-"+std::to_string(seed),s);
        for(int i=0;i<150;++i)s.add_log("test "+std::to_string(i));
        require(s.logs.size()==100 && s.logs.front().text=="test 50","bounded log order");
        record("logs-"+std::to_string(seed),s);
        // Complete several deterministic turn cycles including phase timing and RNG.
        GameState turn;setup(turn,seed);
        for (int round=0;round<4 && !turn.game_over && !turn.game_won;++round) {
            end_turn(turn);
            for(int f=0;f<300 && turn.phase!=TurnPhase::HumanTurn && !turn.game_over && !turn.game_won;++f)
                tick(turn,0.25f);
            record("turn-"+std::to_string(seed)+"-"+std::to_string(round),turn);
        }
        GameState clever;setup(clever,seed);
        auto& z=clever.zombies.front();z->pistol_ammo=3;z->shotgun_ammo=2;z->grenades=2;z->mines=2;z->molotovs=2;z->warp_ammo=2;
        for(int i=0;i<8 && !clever.game_over && z->hp>0;++i) { clever.clever_zombie_use_weapon(0); tick(clever,1.0f); }
        record("clever-"+std::to_string(seed),clever);
    }
}

#ifndef ZOMCHESS_BASELINE
static void scent_navigation() {
    // A solid vertical wall has an opening at the top. The zombie cannot see
    // the opening and must discover it by exploring its own local trail.
    const int w=11,h=11;
    auto grid=std::vector<std::vector<Terrain>>(w,std::vector<Terrain>(h,Terrain::Dirt));
    for(int y=1;y<h;++y)grid[5][y]=Terrain::Wall;
    const auto empty=[](Position){return false;};
    for(unsigned seed:{0u,42u,999u}){
        std::mt19937 rng(seed);ai::ScentMemory m;Position pos{4,5},human{8,5};
        auto next=ai::followScent(m,pos,human,grid,w,h,true,true,empty,rng);
        require(next==pos&&m.bumpSerial==1,"first unknown wall collision spends a step");
        auto lastBump=m.bumpSerial;
        auto learned=m.touchedWalls.size();
        bool arrived=false;
        for(int step=0;step<250;++step){
            next=ai::followScent(m,pos,human,grid,w,h,true,true,empty,rng);
            require(next!=human&&grid[next.x][next.y]!=Terrain::Wall,"legal scent movement");
            require(std::max(std::abs(next.x-pos.x),std::abs(next.y-pos.y))<=1,"one tile per action");
            if(m.bumpSerial!=lastBump){
                require(m.touchedWalls.size()==learned+1,"does not hit a learned wall again");
                learned=m.touchedWalls.size();lastBump=m.bumpSerial;
            }
            pos=next;
            if(std::max(std::abs(pos.x-human.x),std::abs(pos.y-human.y))==1){arrived=true;break;}
        }
        require(arrived,"finds a route around wall by scent and exploration");
        require(ai::followScent(m,pos,human,grid,w,h,true,true,empty,rng)==pos,"stays in attack range");
    }
    // A destroyed wall is discoverable again, and occupancy/water remain legal constraints.
    std::mt19937 rng(42);ai::ScentMemory m;Position pos{4,5},human{8,5};
    require(ai::followScent(m,pos,human,grid,w,h,true,true,empty,rng)==pos,"learn wall");
    grid[5][5]=Terrain::Dirt;
    require(ai::followScent(m,pos,human,grid,w,h,true,true,empty,rng)==Position{5,5},"reopened route");
    ai::ScentMemory restricted;
    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)
        if(dx||dy)grid[pos.x+dx][pos.y+dy]=Terrain::Water;
    require(ai::followScent(restricted,pos,human,grid,w,h,false,true,empty,rng)==pos,"second fast step cannot enter water");
    grid[5][5]=Terrain::Dirt;
    require(ai::followScent(restricted,pos,human,grid,w,h,false,true,[](Position p){return p==Position{5,5};},rng)==pos,"occupied tile cannot be entered");
    // Check the physical field on the actual gameplay path, independently
    // of the legacy distance-only unit scenarios above.
    ai::ScentField field;
    auto clear=std::vector<std::vector<Terrain>>(15,std::vector<Terrain>(15,Terrain::Dirt));
    const Position source{6,7},probe{8,7};
    field.refresh(clear,15,15,source);
    const double open=field.at(probe);
    clear[7][7]=Terrain::Wall;
    field.refresh(clear,15,15,source);
    const double shortWall=field.at(probe);
    for(int y=3;y<=11;++y)clear[7][y]=Terrain::Wall;
    field.refresh(clear,15,15,source);
    const double longWall=field.at(probe);
    require(open>shortWall&&shortWall>longWall&&longWall>0,"longer barrier weakens diffusion");
    clear[7][7]=Terrain::Dirt;
    field.refresh(clear,15,15,source);
    require(field.at(probe)>longWall,"destroyed wall opens airflow");
    field.refresh(clear,15,15,probe);
    require(field.at(probe)==1&&field.at(source)<1,"source moves");
    // Make the wall the only candidate. The real AI may choose a detour
    // immediately in open terrain, but must remember a physical collision.
    GameState s;setup(s,42);s.zombies.resize(1);
    auto& z=*s.zombies.front();z.pos={4,5};s.human.pos={8,5};
    for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)
        if(dx||dy)s.grid[4+dx][5+dy]=Terrain::Wall;
    s.active_zombie_substep=0;
    s.zombie_single_step(0);
    require(z.pos==Position{4,5}&&z.scent.bumpSerial==1,"live zombie learns wall");
    s.zombie_single_step(0);
    require(z.pos==Position{4,5}&&z.scent.bumpSerial==2&&z.scent.touchedWalls.size()==2,"live zombie tries another wall");
    // Actual diffusion-driven detour around a long wall.
    auto map=std::vector<std::vector<Terrain>>(11,std::vector<Terrain>(11,Terrain::Dirt));
    for(int y=1;y<11;++y)map[5][y]=Terrain::Wall;
    field.refresh(map,11,11,{8,5});ai::ScentMemory explorer;Position here{4,5};
    bool reached=false;
    for(int i=0;i<250;++i){
        here=ai::followScent(explorer,here,{8,5},map,11,11,true,true,empty,rng,&field);
        require(map[here.x][here.y]!=Terrain::Wall,"field-driven move stays legal");
        if(std::max(std::abs(here.x-8),std::abs(here.y-5))==1){reached=true;break;}
    }
    require(reached,"diffusion-guided zombie finds opening");
    std::cout<<"PASS scent pursuit, obstacle learning, detours and movement legality\n";
}
static void tutorial_lessons(){
    using tutorial::Lesson;
    GameState s;
    s.active_config.human_hp=77;s.rng.seed(123);
    const auto original=s.serialize_to_string();const auto originalRng=s.rng;
    tutorial::Session t;t.start(s,true);
    auto settle=[&]{
        for(int i=0;i<120;++i){s.advance_frame(.10f);t.update(s);}
    };
    auto turn=[&]{
        s.end_turn_with_banner();
        for(int i=0;i<250&&(!s.game_over&&!s.game_won);++i){
            s.advance_frame(.15f);t.update(s);
            if(t.complete|| (s.phase==TurnPhase::HumanTurn&&s.active_fx.type==FXType::None&&s.explosion_queue.empty()))break;
        }
    };
    require(t.active&&!t.complete&&s.grid[6][7]==Terrain::Water,"tutorial starts");
    // Movement input is currently a frontend operation; set its resulting
    // logical position and run the same pickup/goal checks.
    s.human.pos={6,7};s.human.stamina-=2;t.update(s);require(t.complete,"movement goal");
    t.load(s,Lesson::Loot);s.human.pos={6,7};s.check_loot_pickup();t.update(s);require(t.complete,"loot goal");
    t.load(s,Lesson::Knife);s.input_mode=InputMode::TargetKnife;s.handle_weapon_click(6,7,40,20);settle();require(t.complete,"knife goal");
    t.load(s,Lesson::Guns);
    s.input_mode=InputMode::TargetPistol;s.handle_weapon_click(6,7,40,20);settle();
    s.input_mode=InputMode::TargetShotgun;s.handle_weapon_click(6,7,40,20);settle();require(t.complete,"guns goal");
    t.load(s,Lesson::Explosives);
    s.mine_grid[4][7]=true;--s.human.mines;--s.human.stamina;
    s.input_mode=InputMode::TargetGrenade;s.handle_weapon_click(6,7,40,20);settle();
    s.input_mode=InputMode::TargetMolotov;s.handle_weapon_click(6,7,40,20);settle();
    turn();require(t.complete,"explosives goal");
    t.load(s,Lesson::Ice);require(s.human.is_frozen,"ice setup");s.use_ice_pick();s.human.pos={6,7};t.update(s);require(t.complete,"ice goal");
    t.load(s,Lesson::Warp);s.handle_warp_bolt(1,0);settle();require(t.complete,"warp goal");
    t.load(s,Lesson::Scent);turn();turn();require(t.complete,"scent lesson goal");
    t.load(s,Lesson::Weather);turn();require(t.complete,"weather goal");
    t.load(s,Lesson::Finish);require(s.zombies.size()==6,"six zombie archetypes");turn();turn();require(t.complete,"final lesson goal");
    t.load(s,Lesson::Warp);s.human.hp=0;s.game_over=true;t.update(s);require(!t.complete,"failed lesson not completed");
    t.load(s,Lesson::Warp);require(s.human.hp==12&&!s.game_over&&s.human.warp_ammo==1,"retry resets");
    t.stop(s);require(!t.active&&s.current_scene==GameScene::MainMenu&&s.serialize_to_string()==original&&s.rng==originalRng&&t.savedSurvival,"tutorial restores menu config and RNG");
    std::cout<<"PASS 10 tutorial lessons, retry and restore\n";
}
static void weather_forecast(){
    auto force=[](GameState& s,int event){
        auto& c=s.active_config;
        c.enable_environment=true;
        c.env_prob_clear=event==0?100:0;c.env_prob_wind=event==1?100:0;
        c.env_prob_rain=event==2?100:0;c.env_prob_clouds=event==3?100:0;
        c.env_prob_lightning=event==4?100:0;c.env_prob_heatwave=event==5?100:0;
        c.env_prob_blizzard=event==6?100:0;
    };
    GameState s;setup(s,731);
    require(s.forecast_weather>=0&&s.forecast_weather<GameConstants::Environment::WEATHER_KIND_COUNT,"forecast at initialization");
    force(s,2);
    s.prepare_weather_forecast();
    require(s.forecast_weather==2&&s.forecast_confidence()==100,"single event is certain");
    force(s,0);
    s.resolve_environment_turn();
    require(s.last_environment_event=="Heavy rain"&&s.ambient_weather==FXType::Rain,
            "forecast reserves actual event rather than rolling again");
    s.current_scene=GameScene::Playing;
    s.phase=TurnPhase::HumanTurn;
    s.advance_frame(GameConstants::Timing::FX_RAIN_DURATION+.1f);
    require(s.active_fx.type==FXType::None&&s.ambient_weather==FXType::Rain&&s.can_human_act(),"ambient is independent of blocking FX");
    s.resolve_environment_turn();
    require(s.ambient_weather==FXType::None,"next clear phase removes rain");
    for(int event=0;event<7;++event){
        GameState test;setup(test,100+event);force(test,event);test.prepare_weather_forecast();
        test.resolve_environment_turn();
        const auto expected=event==1?FXType::Wind:event==2?FXType::Rain:event==5?FXType::Heatwave:event==6?FXType::Blizzard:FXType::None;
        require(test.ambient_weather==expected,"only intended weather persists");
    }
    GameState mixed;setup(mixed,42);force(mixed,0);
    mixed.active_config.env_prob_clear=50;mixed.active_config.env_prob_rain=50;
    int hits=0,clear=0;
    for(int i=0;i<1000;++i){
        mixed.prepare_weather_forecast();
        int predicted=mixed.forecast_weather;
        require(predicted==0||predicted==2,"forecast uses enabled event types");
        mixed.resolve_environment_turn();
        const int actual=mixed.last_environment_event=="Clear skies"?0:2;
        hits+=actual==predicted;clear+=actual==0;
    }
    require(hits>860&&hits<940,"forecast accuracy near 90 percent");
    require(clear>440&&clear<560,"actual weather distribution retained");
    mixed.active_config.enable_environment=false;mixed.prepare_weather_forecast();
    require(mixed.forecast_weather==-1,"disabled weather has no forecast");
    std::cout<<"PASS forecast scheduling, accuracy, event distribution and ambient lifetime\n";
}
static void clever_tactics_and_loot(){
    using ai::CleverWeapon;
    auto scenario=[](GameState& s){
        setup(s,42);s.zombies.resize(1);
        s.grid.assign(s.width,std::vector<Terrain>(s.height,Terrain::Dirt));
        s.mine_grid.assign(s.width,std::vector<bool>(s.height,false));
        s.mine_deactivated=s.mine_grid;s.loot_drops.clear();s.active_grenades.clear();
        s.zombies[0]->pos={4,7};s.zombies[0]->hp=s.zombies[0]->max_hp=4;
        s.human.pos={7,7};s.human.hp=10;
    };
    {
        GameState s;scenario(s);auto& z=*s.zombies[0];z.pistol_ammo=2;
        require(ai::chooseCleverAction(s,0).weapon==CleverWeapon::Pistol,"aligned pistol shot");
        s.grid[5][7]=Terrain::Wall;
        require(!s.clever_zombie_use_weapon(0)&&z.pistol_ammo==2,"wall blocks shot, ammo conserved");
        s.grid[5][7]=Terrain::Dirt;
        s.zombies.push_back(std::make_unique<FastZombie>(Position{5,7},2,"ally",ZombieType::Fast));
        require(!s.clever_zombie_use_weapon(0)&&z.pistol_ammo==2,"ally blocks shot, ammo conserved");
        s.zombies.resize(1);s.human.pos={7,8};
        require(!s.clever_zombie_use_weapon(0)&&z.pistol_ammo==2,"unaligned pistol not wasted");
        s.human.pos={5,7};s.human.hp=1;
        require(!s.clever_zombie_use_weapon(0),"lethal bite preferred");
    }
    {
        GameState s;scenario(s);auto& z=*s.zombies[0];z.shotgun_ammo=1;s.human.pos={7,8};
        const auto choice=ai::chooseCleverAction(s,0);
        require(choice.weapon==CleverWeapon::Shotgun,"shotgun can target off-axis human");
        const auto cone=ai::shotgunCells(s,z.pos,choice.direction);
        require(std::find(cone.begin(),cone.end(),s.human.pos)!=cone.end(),"selected cone hits human");
        require(s.clever_zombie_use_weapon(0)&&s.human.hp<10&&z.shotgun_ammo==0,"selected cone executed");
    }
    {
        GameState s;scenario(s);auto& z=*s.zombies[0];z.grenades=1;z.hp=z.max_hp=10;
        s.human.pos={8,7};s.human.hp=1;
        require(ai::chooseCleverAction(s,0).weapon==CleverWeapon::Grenade,"useful grenade considered");
        z.hp=z.max_hp=1;
        require(!s.clever_zombie_use_weapon(0)&&z.grenades==1,"avoid fatal throw risk");
        s.grid[5][7]=Terrain::Wall;
        require(!s.clever_zombie_use_weapon(0),"avoid immediate self-detonation");
    }
    {
        GameState s;scenario(s);auto& z=*s.zombies[0];z.molotovs=1;
        s.human.pos={6,7};
        require(ai::chooseCleverAction(s,0).weapon==CleverWeapon::Molotov,"molotov direct hit");
        s.human.is_frozen=true;
        require(!s.clever_zombie_use_weapon(0)&&z.molotovs==1,"avoid thawing Human");
    }
    {
        GameState s;scenario(s);auto& z=*s.zombies[0];z.mines=1;s.human.pos={6,7};
        auto action=ai::chooseCleverAction(s,0);
        require(action.weapon==CleverWeapon::Mine&&action.mineTile==Position{5,7},"mine likely approach");
        require(s.clever_zombie_use_weapon(0)&&z.mines==0&&s.mine_grid[5][7]&&z.planted_mines.size()==1,"mine placed on selected tile");
        s.zombie_single_step(0);
        require(z.pos!=Position{5,7},"avoid own mine");
    }
    {
        GameState s;scenario(s);auto& z=*s.zombies[0];z.warp_ammo=1;
        s.human.pos={8,7};s.human.hp=1;s.grid[9][7]=Terrain::Wall;
        const Position old=z.pos;
        require(ai::chooseCleverAction(s,0).weapon==CleverWeapon::Warp,"lethal safe warp endpoint");
        require(s.clever_zombie_use_weapon(0)&&z.warp_ammo==0&&s.human.pos==old&&z.pos==Position{8,7},"warp swaps endpoints");
        require(s.active_fx.visual_actor==0,"warp actor cue");
        s.advance_frame(GameConstants::Timing::FX_WARP_DURATION+.1f);
        require(s.human.hp==0&&z.hp==3&&s.game_over,"rift damage applied once to each actor");
    }
    {
        GameState s;scenario(s);auto& z=*s.zombies[0];
        constexpr std::array<LootType,9> types{LootType::Junk,LootType::HealthPotion,LootType::StaminaPotion,
            LootType::PistolAmmo,LootType::ShotgunAmmo,LootType::WarpBolt,LootType::Grenade,LootType::Molotov,LootType::Mine};
        const auto rng=s.rng;
        for(auto type:types){s.loot_drops.push_back({s.human.pos,type});s.loot_drops.push_back({z.pos,type});}
        s.loot_drops.push_back({s.human.pos,LootType::Grenade,0,true});
        s.check_loot_pickup();s.clever_zombie_check_loot_pickup(0);
        require(s.loot_pickup_fx.size()==18&&s.loot_drops.size()==1,"all actual pickups emit cues, frozen does not");
        for(size_t i=0;i<types.size();++i){
            const auto& h=s.loot_pickup_fx[i];const auto& c=s.loot_pickup_fx[i+types.size()];
            require(h.actor==VisualFX::HumanActor&&c.actor==0&&h.type==types[i]&&c.type==types[i],"correct item/actor");
            require(i==0||h.delay>s.loot_pickup_fx[i-1].delay,"stacked reveals are queued");
        }
        require(z.pistol_ammo>0&&z.shotgun_ammo>0&&z.grenades>0&&z.molotovs>0&&z.mines>0&&z.warp_ammo>0&&z.extra_turn,"inventory and potion effects");
        require(s.active_fx.type==FXType::None&&s.rng==rng&&s.can_human_act(),"reveal nonblocking and RNG independent");
        s.advance_frame(GameConstants::Presentation::LOOT_REVEAL_DURATION*10);
        require(s.loot_pickup_fx.empty(),"pickup cues expire");
        s.init_game();require(s.loot_pickup_fx.empty(),"new match resets cues");
    }
    std::cout<<"PASS tactical weapon selection, safe aiming, mine avoidance, warp and loot reveals\n";
}
static void visual_cues() {
    for(Position dir: {Position{1,0},Position{-1,0},Position{0,1},Position{0,-1},Position{1,1},Position{-1,-1}}) {
        GameState s;setup(s,42);
        s.zombies[0]->pos={s.human.pos.x+dir.x,s.human.pos.y+dir.y};
        s.input_mode=InputMode::TargetKnife;
        s.handle_weapon_click(s.zombies[0]->pos.x,s.zombies[0]->pos.y,40,20);
        require(s.active_fx.type==FXType::Knife,"knife cue type");
        require(s.active_fx.visual_actor==VisualFX::HumanActor&&s.active_fx.visual_target==0,"knife actor/target");
        require(s.active_fx.visual_direction==dir&&s.active_fx.visual_origin==s.human.pos&&s.active_fx.visual_damage>0,"knife provenance");
    }
    for(auto mode:{InputMode::TargetGrenade,InputMode::TargetMolotov,InputMode::TargetPistol,InputMode::TargetShotgun}) {
        GameState s;setup(s,42);
        s.input_mode=mode;s.handle_weapon_click(8,7,40,20);
        require(s.active_fx.visual_actor==VisualFX::HumanActor&&s.active_fx.visual_direction==Position{1,0},"human weapon source and direction");
        if(mode==InputMode::TargetGrenade){
            require(s.active_fx.type==FXType::GrenadeFly&&s.active_fx.visual_grenade<s.active_grenades.size(),"grenade flight association");
            require(s.active_grenades[s.active_fx.visual_grenade].thrown_by_human,"human grenade owner");
        }
    }
    // Force the existing pending-attack path at a nonzero zombie index.
    for(Position dir:{Position{1,0},Position{0,-1},Position{1,1},Position{-1,-1}}){
        GameState s;setup(s,42);
        const size_t idx=1;
        s.zombies[idx]->pos={s.human.pos.x-dir.x,s.human.pos.y-dir.y};
        s.phase=TurnPhase::ZombieAnimating;s.active_zombie_idx=idx;s.zombie_phase_count=s.zombies.size();
        s.zombies[idx]->pending_attack=true;s.zombie_action_timer=0;
        s.update_zombie_logic(.21f);
        require(s.attack_animations.size()==1,"melee cue emitted");
        const auto& cue=s.attack_animations.front();
        require(cue.type==(std::abs(dir.x)+std::abs(dir.y)==1?FXType::Bite:FXType::Scratch),"melee kind");
        require(cue.visual_actor==int(idx)&&cue.visual_target==VisualFX::HumanActor&&cue.visual_direction==dir&&cue.visual_origin==s.zombies[idx]->pos,"actual zombie attacker attribution");
    }
    // The tactical policy needs a useful shot, not a random seed that
    // happens to waste ammo at an adjacent target.
    for(auto weapon:{1,2,3,4}){
        GameState s;setup(s,42);s.zombies.resize(1);s.active_grenades.clear();
        s.grid.assign(s.width,std::vector<Terrain>(s.height,Terrain::Dirt));
        s.mine_grid.assign(s.width,std::vector<bool>(s.height,false));
        auto& z=s.zombies.front();z->hp=z->max_hp=10;
        z->pos={4,7};s.human.pos={weapon==3?8:6,7};s.human.hp=1;
        z->pistol_ammo=weapon==1?1:0;z->shotgun_ammo=weapon==2?1:0;
        z->grenades=weapon==3?1:0;z->molotovs=weapon==4?1:0;
        require(s.clever_zombie_use_weapon(0),"clever useful weapon emitted");
        require(s.active_fx.visual_actor==0&&s.active_fx.visual_direction==Position{1,0},"clever weapon attribution");
        if(weapon==3)require(s.active_fx.visual_grenade<s.active_grenades.size()&&!s.active_grenades[s.active_fx.visual_grenade].thrown_by_human,"clever grenade association");
    }
    std::cout<<"PASS human/zombie visual source, target, direction and grenade association\n";
}
#endif

static void benchmark() {
    GameState s;s.width=50;s.height=50;s.grid.assign(50,std::vector<Terrain>(50,Terrain::Water));
    std::size_t sum=0;
    auto t0=std::chrono::steady_clock::now();
    for(int i=0;i<2500;++i)sum+=s.get_conductive_cluster({i%50,(i/50)%50}).size();
    auto t1=std::chrono::steady_clock::now();
    require(sum==6250000,"full-grid BFS");
    std::cout<<"bfs_ms "<<std::chrono::duration<double,std::milli>(t1-t0).count()<<" checksum "<<sum<<'\n';
    s.loot_drops.clear();s.loot_drops.push_back({{7,7},LootType::Junk,0.0f});
    t0=std::chrono::steady_clock::now();
    for(int i=0;i<200000;++i)s.check_loot_on_fire();
    t1=std::chrono::steady_clock::now();
    require(s.loot_drops.size()==1,"loot retained");
    std::cout<<"loot_ms "<<std::chrono::duration<double,std::milli>(t1-t0).count()<<" checksum "<<s.loot_drops.size()<<'\n';
    std::cout<<"sizeof_terrain "<<sizeof(Terrain)<<" sizeof_visual_fx "<<sizeof(VisualFX)<<" sizeof_loot_drop "<<sizeof(LootDrop)<<'\n';
}
int main(int argc,char** argv) {
    try {
#ifndef ZOMCHESS_BASELINE
        if(argc>1&&std::string_view(argv[1])=="--clever-tactics")clever_tactics_and_loot();else
        if(argc>1&&std::string_view(argv[1])=="--weather-forecast")weather_forecast();else
        if(argc>1&&std::string_view(argv[1])=="--tutorial")tutorial_lessons();else
        if(argc>1&&std::string_view(argv[1])=="--scent-navigation")scent_navigation();else
        if(argc>1&&std::string_view(argv[1])=="--visual-cues")visual_cues();else
#endif
        if(argc>1 && std::string_view(argv[1])=="--benchmark")benchmark();else regression();
    }
    catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
