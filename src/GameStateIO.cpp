#include "GameStateModule.h"

static const std::vector<std::string> ALL_EXPECTED_ZOM_FIELDS_STR = {
    "VERSION",
    "MAP_W", "MAP_H",
    "HUMAN_HP", "INITIAL_STAMINA",
    "PISTOL_AMMO", "SHOTGUN_AMMO", "WARP_AMMO",
    "GRENADES", "MINES", "MOLOTOVS",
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
                flat.push_back(std::stoi(peek));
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
            int count = 0; in >> count;
            for (int i = 0; i < count; ++i) {
                int a, b, c; in >> a >> b >> c;
                zombie_spawns.emplace_back(a, b, c);
            }
            continue;
        }
        int v = 0; in >> v;
        found_keys.push_back(key);
        kv[key] = v;
    }
}

GameState::ImportResult GameState::analyze_from_string(const std::string& content) {
    ImportResult res;
    if (content.empty()) return res;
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
    outFile << serialize_to_string();
    outFile.close();
    return true;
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

