#include "GameStateModule.h"
#include <iomanip>

static const std::vector<std::string> ALL_EXPECTED_ZOM_FIELDS_STR = {
    "VERSION",
    "MAP_W", "MAP_H",
    "HUMAN_HP", "INITIAL_STAMINA",
    "PISTOL_AMMO", "SHOTGUN_AMMO", "WARP_AMMO",
    "GRENADES", "MINES", "MOLOTOVS", "BAIT",
    "TURN_LIMIT",
    "ZOM_NORMAL", "ZOM_FAST", "ZOM_EXPLODING", "ZOM_VAMPIRE", "ZOM_SICK", "ZOM_CORRUPTOR",
    "SHIELD", "CUSTOM_MAP", "ENABLE_ENV", "FIXED_STAMINA",
    "RATIO_WALL", "RATIO_WATER", "RATIO_FOREST", "RATIO_DIRT", "RATIO_ICE",
    "CUST_HUMAN_X", "CUST_HUMAN_Y", "CUST_HUMAN_SET",
    "ENV_PROB_CLEAR", "ENV_PROB_WIND", "ENV_PROB_RAIN", "ENV_PROB_CLOUDS",
    "ENV_PROB_LIGHT", "ENV_PROB_HEAT", "ENV_PROB_BLIZ"
};

std::string GameState::serialize_to_string() const {
    std::ostringstream out;
    out << "VERSION "         << GameConstants::GAME_VERSION << "\n";
    out << "MAP_W "           << active_config.map_width << "\n";
    out << "MAP_H "           << active_config.map_height << "\n";
    out << "HUMAN_HP "        << active_config.human_hp << "\n";
    out << "INITIAL_STAMINA " << active_config.initial_stamina << "\n";
    out << "PISTOL_AMMO "     << active_config.pistol_ammo << "\n";
    out << "SHOTGUN_AMMO "    << active_config.shotgun_ammo << "\n";
    out << "WARP_AMMO "       << active_config.warp_charges << "\n";
    out << "BAIT " << active_config.bait << "\n";
    out << "GRENADES "        << active_config.grenades << "\n";
    out << "MINES "           << active_config.mines << "\n";
    out << "MOLOTOVS "        << active_config.molotovs << "\n";
    out << "TURN_LIMIT "      << active_config.turn_limit << "\n";
    out << "ZOM_NORMAL "      << active_config.count_normal << "\n";
    out << "ZOM_FAST "        << active_config.count_fast << "\n";
    out << "ZOM_EXPLODING "   << active_config.count_exploding << "\n";
    out << "ZOM_VAMPIRE "     << active_config.count_vampire << "\n";
    out << "ZOM_SICK "        << active_config.count_sick << "\n";
    out << "ZOM_CORRUPTOR "   << active_config.count_corruptor << "\n";
    out << "SHIELD "          << (active_config.spawn_shield ? 1 : 0) << "\n";
    out << "CUSTOM_MAP "      << (active_config.custom_map_mode ? 1 : 0) << "\n";
    out << "ENABLE_ENV "      << (active_config.enable_environment ? 1 : 0) << "\n";
    out << "FIXED_STAMINA "   << (active_config.fixed_stamina ? 1 : 0) << "\n";
    out << "RATIO_WALL "      << active_config.ratio_wall << "\n";
    out << "RATIO_WATER "     << active_config.ratio_water << "\n";
    out << "RATIO_FOREST "    << active_config.ratio_forest << "\n";
    out << "RATIO_DIRT "      << active_config.ratio_dirt << "\n";
    out << "RATIO_ICE "       << active_config.ratio_ice << "\n";
    out << "CUST_HUMAN_X "    << active_config.custom_human_pos.x << "\n";
    out << "CUST_HUMAN_Y "    << active_config.custom_human_pos.y << "\n";
    out << "CUST_HUMAN_SET "  << (active_config.custom_human_pos_set ? 1 : 0) << "\n";
    out << "ENV_PROB_CLEAR "  << active_config.env_prob_clear << "\n";
    out << "ENV_PROB_WIND "   << active_config.env_prob_wind << "\n";
    out << "ENV_PROB_RAIN "   << active_config.env_prob_rain << "\n";
    out << "ENV_PROB_CLOUDS " << active_config.env_prob_clouds << "\n";
    out << "ENV_PROB_LIGHT "  << active_config.env_prob_lightning << "\n";
    out << "ENV_PROB_HEAT "   << active_config.env_prob_heatwave << "\n";
    out << "ENV_PROB_BLIZ "   << active_config.env_prob_blizzard << "\n";
    if (active_config.custom_map_mode) {
        out << "GRID_DATA\n";
        for (int y = 0; y < active_config.map_height; ++y) {
            for (int x = 0; x < active_config.map_width; ++x)
                out << static_cast<int>(active_config.custom_grid[x][y]) << " ";
            out << "\n";
        }
        out << "ZOMBIE_SPAWNS " << active_config.custom_zombie_spawns.size() << "\n";
        for (const auto& zs : active_config.custom_zombie_spawns)
            out << zs.pos.x << " " << zs.pos.y << " " << static_cast<int>(zs.type) << "\n";
    }
    return out.str();
}

// Shared parse helper used by both analyze_from_string and deserialize_from_string
static void parse_zom_stream(std::istream& in,
    std::vector<std::string>& found_keys,
    std::map<std::string, int>& kv,
    std::string& version_str,
    bool& has_version,
    std::vector<std::vector<int>>& grid_data,
    int& grid_w, int& grid_h,
    std::vector<std::tuple<int,int,int>>& zombie_spawns)
{
    std::string key;
    while (in >> key) {
        if (key == "VERSION") {
            in >> version_str;
            has_version = true;
            found_keys.push_back(key);
            continue;
        }
        if (key == "GRID_DATA") {
            found_keys.push_back(key);
            // Read numeric rows until we hit a non-numeric token
            std::streampos before; std::string peek;
            std::vector<int> flat;
            while (true) {
                before = in.tellg();
                if (!(in >> peek)) break;
                bool is_num = !peek.empty() && (std::isdigit((unsigned char)peek[0]) || peek[0]=='-');
                if (!is_num) { in.seekg(before); break; }
                try { size_t used=0; int v=std::stoi(peek,&used); if(used!=peek.size()) {in.setstate(std::ios::failbit);return;} flat.push_back(v); } catch(...) {in.setstate(std::ios::failbit);return;}
            }
            // Reconstruct grid_data[x][y] later when we know map dims
            // Store flat for now
            if (grid_w > 0 && grid_h > 0) {
                grid_data.assign(grid_w, std::vector<int>(grid_h, 0));
                int idx = 0;
                for (int y = 0; y < grid_h && idx < (int)flat.size(); ++y)
                    for (int x = 0; x < grid_w && idx < (int)flat.size(); ++x)
                        grid_data[x][y] = flat[idx++];
            } else {
                // dims not known yet — store flat[0] as sentinel
                grid_data = {{}}; // non-empty sentinel
            }
            continue;
        }
        if (key == "ZOMBIE_SPAWNS") {
            found_keys.push_back(key);
            int count = 0; if(!(in >> count)||count<0||count>100000){in.setstate(std::ios::failbit);return;}
            for (int i = 0; i < count; ++i) {
                int a, b, c; if(!(in >> a >> b >> c))return;
                zombie_spawns.emplace_back(a, b, c);
            }
            continue;
        }
        int v = 0; if(!(in >> v))return;
        found_keys.push_back(key);
        kv[key] = v;
    }
}

GameState::ImportResult GameState::analyze_from_string(const std::string& content) {
    ImportResult res;
    if (content.empty()) return res;
    auto snapshot=content.find("\nSNAPSHOT 2\n");
    if(snapshot!=std::string::npos) return analyze_from_string(content.substr(0,snapshot+1));
    res.file_opened = true;

    std::istringstream in(content);
    std::vector<std::string> found_keys;
    std::map<std::string, int> kv;
    std::string version_str; bool has_version = false;
    std::vector<std::vector<int>> grid_data;
    int grid_w = 0, grid_h = 0;
    std::vector<std::tuple<int,int,int>> zombie_spawns;

    // Pre-read map dims so GRID_DATA parsing works correctly
    {
        std::istringstream pre(content);
        std::string k; int v;
        while (pre >> k) {
            if (k == "MAP_W") { pre >> grid_w; }
            else if (k == "MAP_H") { pre >> grid_h; }
            else if (k != "VERSION" && k != "GRID_DATA" && k != "ZOMBIE_SPAWNS") { pre >> v; }
            else if (k == "VERSION") { std::string s; pre >> s; }
            else break;
        }
    }

    if(grid_w<1||grid_h<1||grid_w>50||grid_h>50) return res;
    parse_zom_stream(in, found_keys, kv, version_str, has_version, grid_data, grid_w, grid_h, zombie_spawns);
    res.has_version = has_version;
    res.file_version = version_str;
    res.version_match = has_version && (version_str == GameConstants::GAME_VERSION);

    static const std::vector<std::string> STRUCTURAL = {"GRID_DATA","ZOMBIE_SPAWNS"};
    for (const auto& expected : ALL_EXPECTED_ZOM_FIELDS_STR)
        if (std::find(found_keys.begin(), found_keys.end(), expected) == found_keys.end())
            res.missing_fields.push_back(expected);
    for (const auto& found : found_keys) {
        bool isExp = std::find(ALL_EXPECTED_ZOM_FIELDS_STR.begin(), ALL_EXPECTED_ZOM_FIELDS_STR.end(), found) != ALL_EXPECTED_ZOM_FIELDS_STR.end();
        bool isStr = std::find(STRUCTURAL.begin(), STRUCTURAL.end(), found) != STRUCTURAL.end();
        if (!isExp && !isStr) res.unknown_fields.push_back(found);
    }
    // (Sanity warnings omitted for brevity on WASM — the import will auto-clamp bad values)
    return res;
}

bool GameState::deserialize_from_string(const std::string& content) {
    if (content.empty()) return false;
    auto snapshot=content.find("\nSNAPSHOT 2\n");
    if(snapshot!=std::string::npos){
        GameState candidate;
        if(!candidate.restore_snapshot(content)) return false;
        active_config=candidate.active_config;
        imported_snapshot=content;
        return true;
    }
    imported_snapshot.clear();
    std::istringstream in(content);

    active_config = GameConfig{};
    active_config.custom_zombie_spawns.clear();

    // Two-pass: first collect map dims, then parse full content
    {
        std::istringstream pre(content);
        std::string k; int v;
        while (pre >> k) {
            if (k == "MAP_W") { pre >> v; active_config.map_width = v; }
            else if (k == "MAP_H") { pre >> v; active_config.map_height = v; }
            else if (k == "VERSION") { std::string s; pre >> s; }
            else if (k == "GRID_DATA" || k == "ZOMBIE_SPAWNS") break;
            else { pre >> v; }
        }
    }

    std::vector<std::string> found_keys;
    std::map<std::string, int> kv;
    std::string version_str; bool has_version = false;
    std::vector<std::vector<int>> grid_data;
    int grid_w = active_config.map_width;
    int grid_h = active_config.map_height;
    std::vector<std::tuple<int,int,int>> zombie_spawns;

    if(grid_w<1||grid_h<1||grid_w>50||grid_h>50) return false;
    parse_zom_stream(in, found_keys, kv, version_str, has_version, grid_data, grid_w, grid_h, zombie_spawns);

    auto get = [&](const std::string& k, int def) -> int {
        auto it = kv.find(k); return (it != kv.end()) ? it->second : def;
    };
    GameConfig D{};
    active_config.map_width      = get("MAP_W",  D.map_width);
    active_config.map_height     = get("MAP_H",  D.map_height);
    active_config.human_hp       = get("HUMAN_HP", D.human_hp);
    active_config.initial_stamina= get("INITIAL_STAMINA", D.initial_stamina);
    active_config.pistol_ammo    = get("PISTOL_AMMO",  D.pistol_ammo);
    active_config.shotgun_ammo   = get("SHOTGUN_AMMO", D.shotgun_ammo);
    active_config.warp_charges   = get("WARP_AMMO",    D.warp_charges);
    active_config.bait = std::clamp(get("BAIT",0),0,5);
    active_config.grenades       = get("GRENADES",  D.grenades);
    active_config.mines          = get("MINES",     D.mines);
    active_config.molotovs       = get("MOLOTOVS",  D.molotovs);
    active_config.turn_limit     = get("TURN_LIMIT",D.turn_limit);
    active_config.count_normal   = get("ZOM_NORMAL",    D.count_normal);
    active_config.count_fast     = get("ZOM_FAST",      D.count_fast);
    active_config.count_exploding= get("ZOM_EXPLODING", D.count_exploding);
    active_config.count_vampire  = get("ZOM_VAMPIRE",   D.count_vampire);
    active_config.count_sick     = get("ZOM_SICK",      D.count_sick);
    active_config.count_corruptor= get("ZOM_CORRUPTOR", D.count_corruptor);
    active_config.spawn_shield   = get("SHIELD",       0) == 1;
    active_config.custom_map_mode= get("CUSTOM_MAP",   0) == 1;
    active_config.enable_environment = get("ENABLE_ENV", 1) == 1;
    active_config.fixed_stamina  = get("FIXED_STAMINA", 0) == 1;
    active_config.ratio_wall     = get("RATIO_WALL",   D.ratio_wall);
    active_config.ratio_water    = get("RATIO_WATER",  D.ratio_water);
    active_config.ratio_forest   = get("RATIO_FOREST", D.ratio_forest);
    active_config.ratio_dirt     = get("RATIO_DIRT",   D.ratio_dirt);
    active_config.ratio_ice      = get("RATIO_ICE",    D.ratio_ice);
    active_config.custom_human_pos.x   = get("CUST_HUMAN_X", D.custom_human_pos.x);
    active_config.custom_human_pos.y   = get("CUST_HUMAN_Y", D.custom_human_pos.y);
    active_config.custom_human_pos_set = get("CUST_HUMAN_SET", 0) == 1;
    active_config.env_prob_clear     = get("ENV_PROB_CLEAR",  D.env_prob_clear);
    active_config.env_prob_wind      = get("ENV_PROB_WIND",   D.env_prob_wind);
    active_config.env_prob_rain      = get("ENV_PROB_RAIN",   D.env_prob_rain);
    active_config.env_prob_clouds    = get("ENV_PROB_CLOUDS", D.env_prob_clouds);
    active_config.env_prob_lightning = get("ENV_PROB_LIGHT",  D.env_prob_lightning);
    active_config.env_prob_heatwave  = get("ENV_PROB_HEAT",   D.env_prob_heatwave);
    active_config.env_prob_blizzard  = get("ENV_PROB_BLIZ",   D.env_prob_blizzard);

    if (active_config.custom_map_mode && !grid_data.empty()) {
        active_config.custom_grid = {};
        for (int x = 0; x < active_config.map_width; ++x) {
            active_config.custom_grid.push_back({});
            for (int y = 0; y < active_config.map_height; ++y)
                active_config.custom_grid[x].push_back(
                    (x < (int)grid_data.size() && y < (int)grid_data[x].size())
                    ? static_cast<Terrain>(grid_data[x][y]) : Terrain::Dirt);
        }
        active_config.custom_zombie_spawns.clear();
        for (auto& [zx, zy, zt] : zombie_spawns)
            active_config.custom_zombie_spawns.push_back({Position{zx,zy}, static_cast<ZombieType>(zt)});
    }
    return true;
}

// ── File-based wrappers (native only) ────────────────────────────────────────
#ifndef __EMSCRIPTEN__

bool GameState::export_challenge_file(const std::string& path) {
    std::ofstream outFile(path);
    if(!outFile) return false;
    outFile << export_content();
    outFile.close();
    return bool(outFile);
}

GameState::ImportResult GameState::analyze_challenge_file(const std::string& path) {
    std::ifstream inFile(path);
    std::string content((std::istreambuf_iterator<char>(inFile)),
                         std::istreambuf_iterator<char>());
    inFile.close();
    auto res = analyze_from_string(content);
    res.file_opened = true;
    return res;
}

bool GameState::import_challenge_file(const std::string& path) {
    std::ifstream inFile(path);
    std::string content((std::istreambuf_iterator<char>(inFile)),
                         std::istreambuf_iterator<char>());
    inFile.close();
    return deserialize_from_string(content);
}
#endif // !__EMSCRIPTEN__


bool GameState::can_export_snapshot() const {
    return phase==TurnPhase::HumanTurn && !game_over && !game_won &&
        bait_flights.empty() && active_fx.type==FXType::None && explosion_queue.empty() &&
        pending_warp_damage_positions.empty() && !ice_slide_animation.active &&
        airstrike_flyover_remaining<=0.f;
}

std::string GameState::export_content() const {
    if(current_scene==GameScene::Playing) return serialize_snapshot();
    if(!imported_snapshot.empty()) return imported_snapshot;
    GameState generated;
    generated.active_config=active_config;
    generated.init_game();
    return generated.serialize_snapshot();
}

std::string GameState::serialize_snapshot() const {
    GameState header;
    header.active_config=active_config;
    auto& c=header.active_config;
    c.map_width=width;c.map_height=height;c.custom_map_mode=true;
    c.custom_grid=grid;c.custom_human_pos=human.pos;c.custom_human_pos_set=true;
    c.custom_zombie_spawns.clear();
    c.count_normal=c.count_fast=c.count_exploding=c.count_vampire=c.count_sick=c.count_corruptor=0;
    for(const auto& z:zombies) if(z->hp>0){
        c.custom_zombie_spawns.push_back({z->pos,z->type});
        switch(z->type){
            case ZombieType::Clever:++c.count_normal;break;
            case ZombieType::Fast:++c.count_fast;break;
            case ZombieType::Exploding:++c.count_exploding;break;
            case ZombieType::Vampire:++c.count_vampire;break;
            case ZombieType::Sick:++c.count_sick;break;
            case ZombieType::Corruptor:++c.count_corruptor;break;
        }
    }
    std::ostringstream o;
    o<<header.serialize_to_string()<<"SNAPSHOT 2\n";
    o<<current_turn<<' '<<turn_limit<<' '<<reflex_enabled<<' '<<human_sick_stamina_penalty<<' '<<airstrike_turn<<' '<<airstrike_boundary<<' '<<airstrike_calls<<' '<<dark_cloud_active<<' '<<blizzard_active<<' '<<int(ambient_weather)<<' '<<ambient_wind_dx<<' '<<ambient_wind_dy<<' '<<std::quoted(last_environment_event)<<'\n';
    o<<human.hp<<' '<<human.stamina<<' '<<human.pistol_ammo<<' '<<human.shotgun_ammo<<' '<<human.grenades<<' '<<human.mines<<' '<<human.molotovs<<' '<<human.warp_ammo<<' '<<human.bait<<' '<<human.is_burning<<' '<<human.is_paralyzed<<' '<<human.is_frozen<<'\n';
    o<<zombies.size()<<'\n';
    for(const auto& z:zombies){
        o<<z->pos.x<<' '<<z->pos.y<<' '<<int(z->type)<<' '<<z->hp<<' '<<z->max_hp<<' '<<z->is_burning<<' '<<z->is_paralyzed<<' '<<z->is_frozen<<' '<<z->loot_spawned<<' '<<z->has_exploded<<' '<<z->pending_attack<<' '<<z->kill_counted<<' '<<z->pistol_ammo<<' '<<z->shotgun_ammo<<' '<<z->grenades<<' '<<z->molotovs<<' '<<z->mines<<' '<<z->warp_ammo<<' '<<z->extra_turn<<'\n';
        o<<z->planted_mines.size();for(auto p:z->planted_mines)o<<' '<<p.x<<' '<<p.y;o<<'\n';
        o<<z->scent.anchored<<' '<<z->scent.scentAnchor.x<<' '<<z->scent.scentAnchor.y<<' '<<z->scent.visits.size();
        for(auto [k,v]:z->scent.visits)o<<' '<<k<<' '<<v;
        o<<' '<<z->scent.touchedWalls.size();for(auto k:z->scent.touchedWalls)o<<' '<<k;o<<'\n';
    }
    for(int y=0;y<height;++y){for(int x=0;x<width;++x)o<<mine_grid[x][y]<<' '<<mine_deactivated[x][y]<<' ';o<<'\n';}
    o<<baits.size()<<'\n';for(auto p:baits)o<<p.x<<' '<<p.y<<'\n';
    o<<fire_cells.size()<<'\n';for(auto f:fire_cells)o<<f.pos.x<<' '<<f.pos.y<<' '<<f.duration<<'\n';
    o<<loot_drops.size()<<'\n';for(auto l:loot_drops)o<<l.pos.x<<' '<<l.pos.y<<' '<<int(l.type)<<' '<<l.frozen_under_ice<<'\n';
    o<<active_grenades.size()<<'\n';for(auto g:active_grenades)o<<g.active<<' '<<g.pos.x<<' '<<g.pos.y<<' '<<g.turns_left<<' '<<g.frozen_under_ice<<' '<<g.thrown_by_human<<' '<<g.owner_zombie_idx<<' '<<g.last_fuse_turn<<'\n';
    o<<"ZOMBIE_BAIT "<<zombies.size();for(const auto& z:zombies)o<<' '<<z->bait;o<<'\n';
    o<<"END_SNAPSHOT\n";
    return o.str();
}

bool GameState::restore_snapshot(const std::string& content){
    auto offset=content.find("\nSNAPSHOT 2\n");
    if(offset==std::string::npos)return false;
    if(!deserialize_from_string(content.substr(0,offset+1)))return false;
    if(!active_config.custom_map_mode||!active_config.custom_human_pos_set)return false;
    auto valid=[&](Position p){return p.x>=0&&p.y>=0&&p.x<active_config.map_width&&p.y<active_config.map_height;};
    if(!valid(active_config.custom_human_pos))return false;
    for(auto& col:active_config.custom_grid)for(auto t:col)if(int(t)>int(Terrain::Ice))return false;
    init_game();
    grid=active_config.custom_grid;
    human.pos=active_config.custom_human_pos;
    fire_cells.clear();
    std::istringstream i(content.substr(offset+12));
    auto count=[&](size_t& n){return bool(i>>n)&&n<=100000;};
    int weather; if(!(i>>current_turn>>turn_limit>>reflex_enabled>>human_sick_stamina_penalty>>airstrike_turn>>airstrike_boundary>>airstrike_calls>>dark_cloud_active>>blizzard_active>>weather>>ambient_wind_dx>>ambient_wind_dy>>std::quoted(last_environment_event))||weather<0||weather>int(FXType::WarpBolt))return false; ambient_weather=static_cast<FXType>(weather);
    if(!(i>>human.hp>>human.stamina>>human.pistol_ammo>>human.shotgun_ammo>>human.grenades>>human.mines>>human.molotovs>>human.warp_ammo>>human.bait>>human.is_burning>>human.is_paralyzed>>human.is_frozen))return false;
    size_t n;if(!count(n))return false;
    zombies.clear();
    for(size_t j=0;j<n;++j){
        Position p;int type,hp,maxhp;
        if(!(i>>p.x>>p.y>>type>>hp>>maxhp)||!valid(p)||type<0||type>5)return false;
        auto t=static_cast<ZombieType>(type);
        std::unique_ptr<Zombie> z;
        switch(t){
            case ZombieType::Clever:z=std::make_unique<CleverZombie>(p,hp,"Clever Zom",t);break;
            case ZombieType::Fast:z=std::make_unique<FastZombie>(p,hp,"Fast Sprinter",t);break;
            case ZombieType::Exploding:z=std::make_unique<ExplodingZombie>(p,hp,"Exploder",t);break;
            case ZombieType::Vampire:z=std::make_unique<VampireZombie>(p,hp,"Vampire Dracula",t);break;
            case ZombieType::Sick:z=std::make_unique<SickZombie>(p,hp,"Sick Carrier",t);break;
            case ZombieType::Corruptor:z=std::make_unique<CorruptorZombie>(p,hp,"Corruptor",t);break;
        }
        z->max_hp=maxhp;
        if(!(i>>z->is_burning>>z->is_paralyzed>>z->is_frozen>>z->loot_spawned>>z->has_exploded>>z->pending_attack>>z->kill_counted>>z->pistol_ammo>>z->shotgun_ammo>>z->grenades>>z->molotovs>>z->mines>>z->warp_ammo>>z->extra_turn))return false;
        size_t m;if(!count(m))return false;for(size_t k=0;k<m;++k){Position q;if(!(i>>q.x>>q.y)||!valid(q))return false;z->planted_mines.push_back(q);}
        if(!(i>>z->scent.anchored>>z->scent.scentAnchor.x>>z->scent.scentAnchor.y)||!count(m))return false;
        for(size_t k=0;k<m;++k){int key;unsigned v;if(!(i>>key>>v))return false;z->scent.visits[key]=v;}
        if(!count(m))return false;for(size_t k=0;k<m;++k){int key;if(!(i>>key))return false;z->scent.touchedWalls.insert(key);}
        zombies.push_back(std::move(z));
    }
    for(int y=0;y<height;++y)for(int x=0;x<width;++x){bool a,b;if(!(i>>a>>b))return false;mine_grid[x][y]=a;mine_deactivated[x][y]=b;}
    if(!count(n))return false;for(size_t j=0;j<n;++j){Position p;if(!(i>>p.x>>p.y)||!valid(p))return false;baits.push_back(p);}
    if(!count(n))return false;for(size_t j=0;j<n;++j){FireCell f;if(!(i>>f.pos.x>>f.pos.y>>f.duration)||!valid(f.pos))return false;fire_cells.push_back(f);}
    if(!count(n))return false;for(size_t j=0;j<n;++j){LootDrop l;int t;if(!(i>>l.pos.x>>l.pos.y>>t>>l.frozen_under_ice)||!valid(l.pos)||t<0||t>int(LootType::Bait))return false;l.type=static_cast<LootType>(t);loot_drops.push_back(l);}
    if(!count(n))return false;for(size_t j=0;j<n;++j){GrenadeTimer g;if(!(i>>g.active>>g.pos.x>>g.pos.y>>g.turns_left>>g.frozen_under_ice>>g.thrown_by_human>>g.owner_zombie_idx>>g.last_fuse_turn)||!valid(g.pos)||(!g.thrown_by_human&&g.owner_zombie_idx>=zombies.size()))return false;active_grenades.push_back(g);}
    std::string end;if(!(i>>end))return false;
    if(end=="ZOMBIE_BAIT"){size_t m;if(!count(m)||m!=zombies.size())return false;for(auto& z:zombies)if(!(i>>z->bait)||z->bait<0)return false;if(!(i>>end))return false;}
    if(end!="END_SNAPSHOT")return false;
    logs.clear();add_log("Restored snapshot, turn "+std::to_string(current_turn),ImVec4(.6f,.9f,1,1));
    return true;
}
void GameState::start_imported_game(){
    if(imported_snapshot.empty()){init_game();return;}
    const auto content=imported_snapshot;
    restore_snapshot(content);
    imported_snapshot=content;
}
