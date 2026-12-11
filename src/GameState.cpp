#define _USE_MATH_DEFINES

#include "GameState.h"
#include "GameConstants.h"
#include "GameAudio.h"
#include <cmath>
#include <algorithm>
#ifndef __EMSCRIPTEN__
#  include <fstream>
#endif
#include <iostream>
#include <sstream>
#include <map>
#include <queue>
#include <unordered_map>
#include <cctype>

GameState::GameState() : rng(std::random_device{}()) {
    active_config.custom_grid.assign(active_config.map_width, std::vector<Terrain>(active_config.map_height, Terrain::Dirt));
}


// Shorthand helper used throughout GameState
static inline void sfx(const std::string& name) {
    AudioManager::getInstance().playSound(name);
}

int GameState::calculate_available_spawn_cells() {
    int w = active_config.map_width;
    int h = active_config.map_height;
    int total_allowed = 0;
    Position h_pos = active_config.custom_map_mode ? active_config.custom_human_pos : Position{w/2, h/2};

    if (active_config.custom_map_mode) {
        // Custom map: exact cell-by-cell count excluding actual Wall tiles
        for (int x = 0; x < w; ++x) {
            for (int y = 0; y < h; ++y) {
                if (active_config.custom_grid[x][y] == Terrain::Wall) continue;
                if (x == h_pos.x && y == h_pos.y) continue;
                if (active_config.spawn_shield) {
                    if (std::abs(x - h_pos.x) <= GameConstants::MapGen::SPAWN_SHIELD_RADIUS &&
                        std::abs(y - h_pos.y) <= GameConstants::MapGen::SPAWN_SHIELD_RADIUS) continue;
                }
                total_allowed++;
            }
        }
    } else {
        // Random map: estimate based on terrain ratios.
        // Wall tiles block spawning; estimate their count from ratio_wall.
        float total_ratio = static_cast<float>(
            active_config.ratio_wall + active_config.ratio_water +
            active_config.ratio_forest + active_config.ratio_dirt + active_config.ratio_ice);
        if (total_ratio <= 0.f) total_ratio = 100.f;

        int total_cells = w * h;
        int estimated_walls = static_cast<int>(std::round(total_cells * active_config.ratio_wall / total_ratio));

        // Spawn shield: (2*SPAWN_SHIELD_RADIUS+1)^2 cells minus 1 for human pos
        int shield_r = GameConstants::MapGen::SPAWN_SHIELD_RADIUS;
        int shield_side = 2 * shield_r + 1;
        int shield_cells = active_config.spawn_shield
            ? std::min(shield_side * shield_side - 1, total_cells - 1)
            : 0;

        // Available = total - estimated_walls - human tile - shield area
        // (shield area may overlap walls, so we conservatively subtract from non-wall cells)
        int non_wall_cells = total_cells - estimated_walls;
        total_allowed = std::max(0, non_wall_cells - 1 - shield_cells);
    }
    return total_allowed;
}

bool GameState::is_zombie_count_valid() {
    int total_requested_zombies = active_config.count_normal + active_config.count_fast + 
                                  active_config.count_exploding + active_config.count_vampire +
                                  active_config.count_sick + active_config.count_corruptor;
    return total_requested_zombies <= calculate_available_spawn_cells();
}

void GameState::apply_quick_difficulty(int level) {
    active_config.custom_map_mode = false; 
    active_config.spawn_shield = true;
    active_config.map_width = GameConstants::Defaults::MAP_WIDTH;
    active_config.map_height = GameConstants::Defaults::MAP_HEIGHT;
    active_config.enable_environment = true;

    if (level == 0) { // Easy — open map, mild weather, lots of room to maneuver
        active_config.human_hp = GameConstants::Difficulty::Easy::HUMAN_HP;
        active_config.initial_stamina = GameConstants::Difficulty::Easy::INITIAL_STAMINA;
        active_config.turn_limit = GameConstants::Difficulty::Easy::TURN_LIMIT;
        active_config.pistol_ammo = GameConstants::Difficulty::Easy::PISTOL_AMMO; 
        active_config.shotgun_ammo = GameConstants::Difficulty::Easy::SHOTGUN_AMMO;
        active_config.grenades = GameConstants::Difficulty::Easy::GRENADES;     
        active_config.mines = GameConstants::Difficulty::Easy::MINES;
        active_config.molotovs = GameConstants::Difficulty::Easy::MOLOTOVS;
        active_config.count_normal = GameConstants::Difficulty::Easy::COUNT_NORMAL; 
        active_config.count_fast = GameConstants::Difficulty::Easy::COUNT_FAST;
        active_config.count_exploding = GameConstants::Difficulty::Easy::COUNT_EXPLODING; 
        active_config.count_vampire = GameConstants::Difficulty::Easy::COUNT_VAMPIRE; 
        active_config.count_sick = GameConstants::Difficulty::Easy::COUNT_SICK;
        active_config.count_corruptor = GameConstants::Difficulty::Easy::COUNT_CORRUPTOR;
        // Terrain: mostly open dirt, light obstacles, small water/forest patches, no ice
        active_config.ratio_dirt = GameConstants::MapGen::INVALID_RATIO_DIRT;
        active_config.ratio_wall = 8;
        active_config.ratio_water = GameConstants::MapGen::INVALID_RATIO_WATER;
        active_config.ratio_forest = 18;
        active_config.ratio_ice = 4;
        // Weather: mostly clear, light wind/rain, rare extremes
        active_config.env_prob_clear = 60;
        active_config.env_prob_wind = 14;
        active_config.env_prob_rain = 12;
        active_config.env_prob_clouds = 4;
        active_config.env_prob_lightning = 4;
        active_config.env_prob_heatwave = 3;
        active_config.env_prob_blizzard = 3;
    } 
    else if (level == 1) { // Medium — balanced terrain, varied weather
        active_config.human_hp = GameConstants::Difficulty::Medium::HUMAN_HP;
        active_config.initial_stamina = GameConstants::Difficulty::Medium::INITIAL_STAMINA;
        active_config.turn_limit = GameConstants::Difficulty::Medium::TURN_LIMIT;
        active_config.pistol_ammo = GameConstants::Difficulty::Medium::PISTOL_AMMO; 
        active_config.shotgun_ammo = GameConstants::Difficulty::Medium::SHOTGUN_AMMO;
        active_config.grenades = GameConstants::Difficulty::Medium::GRENADES;     
        active_config.mines = GameConstants::Difficulty::Medium::MINES;
        active_config.molotovs = GameConstants::Difficulty::Medium::MOLOTOVS;
        active_config.count_normal = GameConstants::Difficulty::Medium::COUNT_NORMAL; 
        active_config.count_fast = GameConstants::Difficulty::Medium::COUNT_FAST;
        active_config.count_exploding = GameConstants::Difficulty::Medium::COUNT_EXPLODING; 
        active_config.count_vampire = GameConstants::Difficulty::Medium::COUNT_VAMPIRE; 
        active_config.count_sick = GameConstants::Difficulty::Medium::COUNT_SICK;
        active_config.count_corruptor = GameConstants::Difficulty::Medium::COUNT_CORRUPTOR;
        // Terrain: balanced mix with moderate hazards
        active_config.ratio_dirt = 52;
        active_config.ratio_wall = GameConstants::MapGen::INVALID_RATIO_WALL;
        active_config.ratio_water = 12;
        active_config.ratio_forest = 18;
        active_config.ratio_ice = 8;
        // Weather: balanced, all events possible
        active_config.env_prob_clear = 50;
        active_config.env_prob_wind = 14;
        active_config.env_prob_rain = 12;
        active_config.env_prob_clouds = 4;
        active_config.env_prob_lightning = 8;
        active_config.env_prob_heatwave = 6;
        active_config.env_prob_blizzard = 6;
    } 
    else if (level == 2) { // Hard — dense terrain, hostile weather
        active_config.human_hp = GameConstants::Difficulty::Hard::HUMAN_HP;
        active_config.initial_stamina = GameConstants::Difficulty::Hard::INITIAL_STAMINA;
        active_config.turn_limit = GameConstants::Difficulty::Hard::TURN_LIMIT;
        active_config.pistol_ammo = GameConstants::Difficulty::Hard::PISTOL_AMMO;  
        active_config.shotgun_ammo = GameConstants::Difficulty::Hard::SHOTGUN_AMMO;
        active_config.grenades = GameConstants::Difficulty::Hard::GRENADES;     
        active_config.mines = GameConstants::Difficulty::Hard::MINES;
        active_config.molotovs = GameConstants::Difficulty::Hard::MOLOTOVS;
        active_config.count_normal = GameConstants::Difficulty::Hard::COUNT_NORMAL; 
        active_config.count_fast = GameConstants::Difficulty::Hard::COUNT_FAST;
        active_config.count_exploding = GameConstants::Difficulty::Hard::COUNT_EXPLODING; 
        active_config.count_vampire = GameConstants::Difficulty::Hard::COUNT_VAMPIRE; 
        active_config.count_sick = GameConstants::Difficulty::Hard::COUNT_SICK;
        active_config.count_corruptor = GameConstants::Difficulty::Hard::COUNT_CORRUPTOR;
        // Terrain: more walls/water/ice, less open space
        active_config.ratio_dirt = 42;
        active_config.ratio_wall = 13;
        active_config.ratio_water = 14;
        active_config.ratio_forest = 16;
        active_config.ratio_ice = 15;
        // Weather: less clear, more dangerous events
        active_config.env_prob_clear = 38;
        active_config.env_prob_wind = 14;
        active_config.env_prob_rain = 12;
        active_config.env_prob_clouds = 6;
        active_config.env_prob_lightning = 12;
        active_config.env_prob_heatwave = 9;
        active_config.env_prob_blizzard = 9;
    }
    else { // Unfair — chaotic terrain, extreme weather
        active_config.human_hp = GameConstants::Difficulty::Unfair::HUMAN_HP;
        active_config.initial_stamina = GameConstants::Difficulty::Unfair::INITIAL_STAMINA;
        active_config.turn_limit = GameConstants::Difficulty::Unfair::TURN_LIMIT;
        active_config.pistol_ammo = GameConstants::Difficulty::Unfair::PISTOL_AMMO;  
        active_config.shotgun_ammo = GameConstants::Difficulty::Unfair::SHOTGUN_AMMO;
        active_config.grenades = GameConstants::Difficulty::Unfair::GRENADES;     
        active_config.mines = GameConstants::Difficulty::Unfair::MINES;
        active_config.molotovs = GameConstants::Difficulty::Unfair::MOLOTOVS;
        active_config.count_normal = GameConstants::Difficulty::Unfair::COUNT_NORMAL; 
        active_config.count_fast = GameConstants::Difficulty::Unfair::COUNT_FAST;
        active_config.count_exploding = GameConstants::Difficulty::Unfair::COUNT_EXPLODING; 
        active_config.count_vampire = GameConstants::Difficulty::Unfair::COUNT_VAMPIRE; 
        active_config.count_sick = GameConstants::Difficulty::Unfair::COUNT_SICK;
        active_config.count_corruptor = GameConstants::Difficulty::Unfair::COUNT_CORRUPTOR;
        // Terrain: heavily obstructed, lots of ice and water hazards
        active_config.ratio_dirt = 32;
        active_config.ratio_wall = 15;
        active_config.ratio_water = 16;
        active_config.ratio_forest = 14;
        active_config.ratio_ice = 23;
        // Weather: rarely clear, frequent extreme events
        active_config.env_prob_clear = 22;
        active_config.env_prob_wind = 14;
        active_config.env_prob_rain = 12;
        active_config.env_prob_clouds = 6;
        active_config.env_prob_lightning = 16;
        active_config.env_prob_heatwave = 15;
        active_config.env_prob_blizzard = 15;
    }
}

// Canonical set of scalar KEY fields written by export_challenge_file.
// These functions use std::fstream and are not available on WebAssembly (WASM).
// On WASM the caller-side code is also guarded with #ifndef __EMSCRIPTEN__
// so these will never be called — but we still compile them out to avoid
// linker errors from missing fstream symbols on older Emscripten toolchains.

// ── String-based serialize/deserialize — platform-independent ────────────────
void GameState::init_game() {
    ++visual_generation;
    scent_field.reset();
    ice_slide_animation={};
    wind_push_animations.clear();
    terrain_transitions.clear();
    explosion_queue={};
    turn_banner_fx={};
    zombies.clear(); 
    logs.clear();
    fire_cells.clear();
    loot_drops.clear();
    floating_texts.clear();
    loot_pickup_fx.clear();
    attack_animations.clear();
    active_grenades.clear();
    active_fx = VisualFX{};
    pending_warp_damage_positions.clear();
    dark_cloud_active = false;
    blizzard_active   = false;
    last_environment_event = "Clear skies";
    ambient_weather=FXType::None;ambient_wind_dx=ambient_wind_dy=0;
    forecast_weather=pending_weather=-1;
    game_over = false; 
    game_won = false;
    current_turn = GameConstants::Logic::INITIAL_TURN;
    phase = TurnPhase::HumanTurn; 
    input_mode = InputMode::MoveMode;
    kills_this_turn = 0;
    multikill_banner.clear();
    pending_multikill_banner.clear();
    pending_multikill_count = 0;
    multikill_banner_timer = 0.0f;

    width = active_config.map_width;
    height = active_config.map_height;
    turn_limit = active_config.turn_limit;
    
    human.hp = active_config.human_hp;
    human.stamina = active_config.initial_stamina;
    human.pistol_ammo = active_config.pistol_ammo;
    human.shotgun_ammo = active_config.shotgun_ammo;
    human.grenades = active_config.grenades;
    human.mines = active_config.mines;
    human.molotovs = active_config.molotovs;
    human.warp_ammo = active_config.warp_charges;
    human.is_burning = false;
    human.is_paralyzed = false;
    human.is_frozen = false;

    mine_grid.assign(width, std::vector<bool>(height, false));
    mine_deactivated.assign(width, std::vector<bool>(height, false));

    if (active_config.custom_map_mode) {
        if (active_config.custom_grid.size() != static_cast<size_t>(width) || 
            active_config.custom_grid[0].size() != static_cast<size_t>(height)) {
            active_config.custom_grid.assign(width, std::vector<Terrain>(height, Terrain::Dirt));
            active_config.custom_human_pos_set = false;
        }
        grid = active_config.custom_grid;
        if (active_config.custom_human_pos_set) {
            human.pos = active_config.custom_human_pos;
            if (grid[human.pos.x][human.pos.y] == Terrain::Wall) {
                grid[human.pos.x][human.pos.y] = Terrain::Dirt;
            }
        } else {
            std::uniform_int_distribution<int> dist_hx(0, width - 1);
            std::uniform_int_distribution<int> dist_hy(0, height - 1);
            human.pos = {dist_hx(rng), dist_hy(rng)};
            int attempts = 0;
            while (grid[human.pos.x][human.pos.y] == Terrain::Wall && attempts < GameConstants::MapGen::HUMAN_SPAWN_ATTEMPTS) {
                human.pos = {dist_hx(rng), dist_hy(rng)};
                attempts++;
            }
            if (grid[human.pos.x][human.pos.y] == Terrain::Wall) {
                grid[human.pos.x][human.pos.y] = Terrain::Dirt;
            }
        }
    } 
    else {
        grid.assign(width, std::vector<Terrain>(height, Terrain::Dirt));
        
        float total_ratio = active_config.ratio_wall + active_config.ratio_water + active_config.ratio_forest + active_config.ratio_dirt + active_config.ratio_ice;
        if (total_ratio <= 0.0f) {
            active_config.ratio_wall = GameConstants::MapGen::INVALID_RATIO_WALL;
            active_config.ratio_water = GameConstants::MapGen::INVALID_RATIO_WATER;
            active_config.ratio_forest = GameConstants::MapGen::INVALID_RATIO_FOREST;
            active_config.ratio_dirt = GameConstants::MapGen::INVALID_RATIO_DIRT;
            active_config.ratio_ice = GameConstants::MapGen::INVALID_RATIO_ICE;
            total_ratio = 100.0f;
        }

        int total_cells = width * height;
        int target_wall = std::round(total_cells * (active_config.ratio_wall / total_ratio));
        int target_water = std::round(total_cells * (active_config.ratio_water / total_ratio));
        int target_forest = std::round(total_cells * (active_config.ratio_forest / total_ratio));
        int target_ice = std::round(total_cells * (active_config.ratio_ice / total_ratio));

        auto grow_terrain = [&](Terrain t, int target_count, float cluster_prob) {
            int current_count = 0;
            for (int x = 0; x < width; ++x) {
                for (int y = 0; y < height; ++y) {
                    if (grid[x][y] == t) current_count++;
                }
            }
            std::vector<Position> frontier;
            std::uniform_int_distribution<int> dist_x(0, width - 1);
            std::uniform_int_distribution<int> dist_y(0, height - 1);
            std::uniform_real_distribution<float> prob(0.0f, 1.0f);
            
            while (current_count < target_count) {
                int sx = dist_x(rng);
                int sy = dist_y(rng);
                int attempts = 0;
                while (grid[sx][sy] != Terrain::Dirt && attempts < GameConstants::MapGen::TERRAIN_SEED_ATTEMPTS) {
                    sx = dist_x(rng);
                    sy = dist_y(rng);
                    attempts++;
                }
                if (attempts >= 200) break;
                grid[sx][sy] = t;
                current_count++;
                if (current_count >= target_count) break;
                
                frontier.clear();
                frontier.push_back(Position{sx, sy});
                
                size_t front_idx = 0;
                while (front_idx < frontier.size() && current_count < target_count) {
                    Position curr = frontier[front_idx++];
                    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
                    int indices[4] = {0, 1, 2, 3};
                    std::shuffle(indices, indices + 4, rng);
                    for (int i = 0; i < 4; ++i) {
                        int nx = curr.x + dirs[indices[i]][0];
                        int ny = curr.y + dirs[indices[i]][1];
                        if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                            if (grid[nx][ny] == Terrain::Dirt) {
                                if (prob(rng) < cluster_prob) {
                                    grid[nx][ny] = t;
                                    current_count++;
                                    frontier.push_back(Position{nx, ny});
                                    if (current_count >= target_count) break;
                                }
                            }
                        }
                    }
                }
            }
        };

        grow_terrain(Terrain::Water, target_water, GameConstants::MapGen::CLUSTER_PROB_WATER);
        grow_terrain(Terrain::Forest, target_forest, GameConstants::MapGen::CLUSTER_PROB_FOREST);
        grow_terrain(Terrain::Wall, target_wall, GameConstants::MapGen::CLUSTER_PROB_WALL);
        grow_terrain(Terrain::Ice, target_ice, GameConstants::MapGen::CLUSTER_PROB_WATER); // Ice clusters like water

        std::uniform_int_distribution<int> dist_x(0, width - 1);
        std::uniform_int_distribution<int> dist_y(0, height - 1);

        human.pos = {dist_x(rng), dist_y(rng)};
        int spawn_attempts = 0;
        while (grid[human.pos.x][human.pos.y] == Terrain::Wall && spawn_attempts < GameConstants::MapGen::HUMAN_SPAWN_ATTEMPTS) {
            human.pos = {dist_x(rng), dist_y(rng)};
            spawn_attempts++;
        }
        if (grid[human.pos.x][human.pos.y] == Terrain::Wall) {
            grid[human.pos.x][human.pos.y] = Terrain::Dirt;
        }

        // Override with manually pinned position if set
        if (active_config.custom_human_pos_set) {
            int px = std::max(0, std::min(width  - 1, active_config.custom_human_pos.x));
            int py = std::max(0, std::min(height - 1, active_config.custom_human_pos.y));
            human.pos = {px, py};
            if (grid[human.pos.x][human.pos.y] == Terrain::Wall)
                grid[human.pos.x][human.pos.y] = Terrain::Dirt;
        }
    }

    if (active_config.custom_map_mode) {
        auto zombie_name = [](ZombieType t) -> std::string {
            switch (t) {
                case ZombieType::Clever:     return "Clever Zom";
                case ZombieType::Fast:       return "Fast Sprinter";
                case ZombieType::Exploding:  return "Exploder";
                case ZombieType::Vampire:    return "Vampire Dracula";
                case ZombieType::Sick:       return "Sick Carrier";
                case ZombieType::Corruptor:  return "Corruptor";
            }
            return "Zombie";
        };
        auto zombie_hp = [](ZombieType t) -> int {
            switch (t) {
                case ZombieType::Clever:     return GameConstants::Zombies::BASE_HP_NORMAL;
                case ZombieType::Fast:       return GameConstants::Zombies::BASE_HP_FAST;
                case ZombieType::Exploding:  return GameConstants::Zombies::BASE_HP_EXPLODING;
                case ZombieType::Vampire:    return GameConstants::Zombies::BASE_HP_VAMPIRE;
                case ZombieType::Sick:       return GameConstants::Zombies::BASE_HP_SICK;
                case ZombieType::Corruptor:  return GameConstants::Zombies::BASE_HP_CORRUPTOR;
            }
            return 1;
        };
        for (const auto& zs : active_config.custom_zombie_spawns) {
            if (zs.pos.x < 0 || zs.pos.x >= width || zs.pos.y < 0 || zs.pos.y >= height) continue;
            if (grid[zs.pos.x][zs.pos.y] == Terrain::Wall) continue;
            if (zs.pos == human.pos) continue;
            int hp = zombie_hp(zs.type);
            std::string name = zombie_name(zs.type);
            if (zs.type == ZombieType::Clever) zombies.push_back(std::make_unique<CleverZombie>(zs.pos, hp, name, zs.type));
            else if (zs.type == ZombieType::Fast) zombies.push_back(std::make_unique<FastZombie>(zs.pos, hp, name, zs.type));
            else if (zs.type == ZombieType::Exploding) zombies.push_back(std::make_unique<ExplodingZombie>(zs.pos, hp, name, zs.type));
            else if (zs.type == ZombieType::Vampire) zombies.push_back(std::make_unique<VampireZombie>(zs.pos, hp, name, zs.type));
            else if (zs.type == ZombieType::Sick) zombies.push_back(std::make_unique<SickZombie>(zs.pos, hp, name, zs.type));
            else if (zs.type == ZombieType::Corruptor) zombies.push_back(std::make_unique<CorruptorZombie>(zs.pos, hp, name, zs.type));
        }
    } else {
        std::uniform_int_distribution<int> dist_x(0, width - 1);
        std::uniform_int_distribution<int> dist_y(0, height - 1);

        auto spawn_zombie_lambda = [&](ZombieType z_type, int count, const std::string& name, int max_hp) {
            for (int i = 0; i < count; ++i) {
                Position z_pos = {dist_x(rng), dist_y(rng)};
                int attempts = 0;
                while (true) {
                    bool invalid_pos = false;
                    if (grid[z_pos.x][z_pos.y] == Terrain::Wall) invalid_pos = true;
                    if (z_pos == human.pos) invalid_pos = true;
                    if (active_config.spawn_shield && std::abs(z_pos.x - human.pos.x) <= GameConstants::MapGen::SPAWN_SHIELD_RADIUS && std::abs(z_pos.y - human.pos.y) <= GameConstants::MapGen::SPAWN_SHIELD_RADIUS) invalid_pos = true;
                    for (const auto& z : zombies) { if (z->pos == z_pos) { invalid_pos = true; break; } }
                    if (!invalid_pos || attempts > GameConstants::MapGen::ZOMBIE_SPAWN_ATTEMPTS) break;
                    z_pos = {dist_x(rng), dist_y(rng)};
                    attempts++;
                }
                if (grid[z_pos.x][z_pos.y] == Terrain::Wall) {
                    grid[z_pos.x][z_pos.y] = Terrain::Dirt;
                }
                if (z_type == ZombieType::Clever) zombies.push_back(std::make_unique<CleverZombie>(z_pos, max_hp, name, z_type));
                else if (z_type == ZombieType::Fast) zombies.push_back(std::make_unique<FastZombie>(z_pos, max_hp, name, z_type));
                else if (z_type == ZombieType::Exploding) zombies.push_back(std::make_unique<ExplodingZombie>(z_pos, max_hp, name, z_type));
                else if (z_type == ZombieType::Vampire) zombies.push_back(std::make_unique<VampireZombie>(z_pos, max_hp, name, z_type));
                else if (z_type == ZombieType::Sick) zombies.push_back(std::make_unique<SickZombie>(z_pos, max_hp, name, z_type));
                else if (z_type == ZombieType::Corruptor) zombies.push_back(std::make_unique<CorruptorZombie>(z_pos, max_hp, name, z_type));
            }
        };

        spawn_zombie_lambda(ZombieType::Clever, active_config.count_normal, "Clever Zom", GameConstants::Zombies::BASE_HP_NORMAL);
        spawn_zombie_lambda(ZombieType::Fast, active_config.count_fast, "Fast Sprinter", GameConstants::Zombies::BASE_HP_FAST);
        spawn_zombie_lambda(ZombieType::Exploding, active_config.count_exploding, "Exploder", GameConstants::Zombies::BASE_HP_EXPLODING);
        spawn_zombie_lambda(ZombieType::Vampire, active_config.count_vampire, "Vampire Dracula", GameConstants::Zombies::BASE_HP_VAMPIRE);
        spawn_zombie_lambda(ZombieType::Sick, active_config.count_sick, "Sick Carrier", GameConstants::Zombies::BASE_HP_SICK);
        spawn_zombie_lambda(ZombieType::Corruptor, active_config.count_corruptor, "Corruptor", GameConstants::Zombies::BASE_HP_CORRUPTOR);
    }

    //add_log("Tactical Battleground initialized with dynamic safety boundaries!", ImVec4(0, 1, 1, 1));
    add_log("=== HUMAN TURN " + std::to_string(current_turn) + " START ===", ImVec4(1.0f, 0.95f, 0.25f, 1.0f));
    turn_banner_fx.type = FXType::Electricity;
    turn_banner_fx.timer = GameConstants::Timing::FX_TURN_BANNER_DURATION;
    turn_banner_fx.max_duration = GameConstants::Timing::FX_TURN_BANNER_DURATION;
    turn_banner_fx.banner_text = "";
    prepare_weather_forecast();
}

void GameState::add_log(const std::string& text, ImVec4 color) { 
    std::string out = text;
    if (use_vietnamese) {
        static const std::unordered_map<std::string, std::string> exact = {
            {"Tactical Battleground initialized with dynamic safety boundaries!", "Chien truong da khoi tao thanh cong voi ranh gioi an toan dong."},
            {"[ENV] Clear skies. Nothing happens.", "[MT] Troi quang. Khong co gi xay ra."},
            {"-> Human is struck by lightning! -1 HP.", "-> Human bi set danh! -1 HP."},
            {"-> Molotov landed in water. Fizzled out!", "-> Bom xang roi xuong nuoc va tat."},
            {"-> Molotov created a fire zone!", "-> Bom xang tao ra vung lua!"},
            {"[RADIO] Pistol shot hits no target.", "[RADIO] Phat ban luc khong trung muc tieu."}
        };
        auto it = exact.find(text);
        if (it != exact.end()) out = it->second;
        else if (text.rfind("=== HUMAN TURN ", 0) == 0 && text.find(" START ===") != std::string::npos) {
            std::string turn = text.substr(14, text.find(" START ===") - 14);
            out = "=== BAT DAU LUOT HUMAN " + turn + " ===";
        } else if (text.rfind("[RADIO] Pistol round lands on Zombie #", 0) == 0) {
            out = "[RADIO] Dan luc trung Zombie #" + text.substr(37);
        } else if (text.rfind("[RADIO] Pistol round misses Zombie #", 0) == 0) {
            out = "[RADIO] Dan luc hut Zombie #" + text.substr(38);
        } else if (text.rfind("[RADIO] Blade connects with Zombie #", 0) == 0) {
            out = "[RADIO] Dao da trung Zombie #" + text.substr(34);
        } else if (text.rfind("[RADIO] Shotgun blast rips through Zombie #", 0) == 0) {
            out = "[RADIO] Dan shotgun xe nat Zombie #" + text.substr(41);
        } else if (text.rfind("[RADIO] Zombie #", 0) == 0 && text.find(" collided with Zombie #") != std::string::npos) {
            size_t pos1 = 16;
            size_t pos2 = text.find(" collided with Zombie #");
            std::string z1 = text.substr(pos1, pos2 - pos1);
            size_t pos3 = pos2 + 23;
            size_t pos4 = text.find(". Both take 1 collision damage.");
            std::string z2 = text.substr(pos3, pos4 - pos3);
            out = "[RADIO] Zombie #" + z1 + " va cham voi Zombie #" + z2 + ". Ca hai nhan 1 sat thuong va dap.";
        } else if (text.rfind("[RADIO] Shotgun recoil pushes Human back 1 tile.", 0) == 0) {
            out = "[RADIO] Luc giat shotgun day lui Human 1 o.";
        } else if (text.rfind("[RADIO] Recoil impact! Human loses 1 HP and the wall is destroyed.", 0) == 0) {
            out = "[RADIO] Va dap luc giat! Human mat 1 HP va o tuong bi pha huy.";
        } else if (text.rfind("[EXPLOSION] Wall at (", 0) == 0 && text.find(") destroyed.") != std::string::npos) {
            size_t pos1 = 21;
            size_t pos2 = text.find(") destroyed.");
            std::string coords = text.substr(pos1, pos2 - pos1);
            out = "[RADIO] Tuong tai (" + coords + ") bi pha huy boi vu no.";
        } else if (text.rfind("[RADIO] Grenade timer expires. Detonation!", 0) == 0) {
            out = "[RADIO] Het thoi gian no cua luu dan. Kich no!";
        } else if (text.rfind("[FIRE] ", 0) == 0) {
            out = "[LUA] " + text.substr(7);
        } else if (text.rfind("[ENV] ", 0) == 0) {
            out = "[MT] " + text.substr(6);
        } else if (text.rfind("[SHOCK] ", 0) == 0) {
            out = "[DIEN] " + text.substr(8);
        }
    }
    logs.push_back({out, color}); 
    if (logs.size() > GameConstants::Presentation::LOG_MAX_LINES) logs.pop_front();
}

int GameState::distance(Position p1, Position p2) { 
    return std::max(std::abs(p1.x - p2.x), std::abs(p1.y - p2.y)); 
}

std::pair<int, int> GameState::get_8_direction(int dx, int dy) { 
    if (dx == 0 && dy == 0) return {0, 0}; 
    if (std::abs(dx) == std::abs(dy)) return {dx > 0 ? 1 : -1, dy > 0 ? 1 : -1}; 
    if (std::abs(dx) > std::abs(dy)) return {dx > 0 ? 1 : -1, 0}; 
    return {0, dy > 0 ? 1 : -1}; 
}

sf::Vector2f GameState::getCellCenter(int x, int y, float cellSize, float offset) { 
    return sf::Vector2f(x * cellSize + offset + cellSize / 2.0f, y * cellSize + offset + cellSize / 2.0f); 
}

bool GameState::is_blocked_by_wall(Position start, Position end) const {
    int dx = end.x - start.x;
    int dy = end.y - start.y;
    int steps = std::max(std::abs(dx), std::abs(dy));
    if (steps == 0) return false;

    int prev_cx = start.x;
    int prev_cy = start.y;

    for (int i = 1; i <= steps; ++i) {
        float t = (float)i / steps;
        float fx = start.x + dx * t;
        float fy = start.y + dy * t;
        
        bool x_half = (std::abs(fx - std::round(fx)) == 0.5f);
        bool y_half = (std::abs(fy - std::round(fy)) == 0.5f);
        
        int cx1 = std::floor(fx);
        int cx2 = std::ceil(fx);
        int cy1 = std::floor(fy);
        int cy2 = std::ceil(fy);

        if (i < steps) {
            // For half-cell positions, require that ALL relevant adjacent cells are walls
            // to block the path. A blast can pass through if at least one side is open.
            if (x_half && y_half) {
                // Path passes through a corner — block only if both adjacent cells on the path are walls
                bool w_tl = (cx1 >= 0 && cx1 < width && cy1 >= 0 && cy1 < height && grid[cx1][cy1] == Terrain::Wall);
                bool w_tr = (cx2 >= 0 && cx2 < width && cy1 >= 0 && cy1 < height && grid[cx2][cy1] == Terrain::Wall);
                bool w_bl = (cx1 >= 0 && cx1 < width && cy2 >= 0 && cy2 < height && grid[cx1][cy2] == Terrain::Wall);
                bool w_br = (cx2 >= 0 && cx2 < width && cy2 >= 0 && cy2 < height && grid[cx2][cy2] == Terrain::Wall);
                // Block if both cells along the direction of travel are walls
                int sdx = (dx > 0) ? 1 : -1;
                int sdy = (dy > 0) ? 1 : -1;
                bool side1_blocked = (sdx > 0 && sdy > 0) ? (w_tr && w_bl) : 
                                     (sdx > 0 && sdy < 0) ? (w_tl && w_br) :
                                     (sdx < 0 && sdy > 0) ? (w_tr && w_bl) :
                                     (w_tl && w_br);
                if (side1_blocked) return true;
            } else if (x_half) {
                // Path passes between two horizontal cells — block only if both are walls
                bool w1 = (cx1 >= 0 && cx1 < width && cy1 >= 0 && cy1 < height && grid[cx1][cy1] == Terrain::Wall);
                bool w2 = (cx2 >= 0 && cx2 < width && cy1 >= 0 && cy1 < height && grid[cx2][cy1] == Terrain::Wall);
                if (w1 && w2) return true;
            } else if (y_half) {
                // Path passes between two vertical cells — block only if both are walls
                bool w1 = (cx1 >= 0 && cx1 < width && cy1 >= 0 && cy1 < height && grid[cx1][cy1] == Terrain::Wall);
                bool w2 = (cx1 >= 0 && cx1 < width && cy2 >= 0 && cy2 < height && grid[cx1][cy2] == Terrain::Wall);
                if (w1 && w2) return true;
            } else {
                // Path passes through the center of a cell — standard check
                if (cx1 >= 0 && cx1 < width && cy1 >= 0 && cy1 < height && grid[cx1][cy1] == Terrain::Wall) return true;
            }
        }

        int curr_cx = std::round(fx);
        int curr_cy = std::round(fy);
        
        prev_cx = curr_cx;
        prev_cy = curr_cy;
    }
    return false;
}

void GameState::check_fire_interactions() {
    // Water tile extinguishes burning
    if (grid[human.pos.x][human.pos.y] == Terrain::Water) {
        if (human.is_burning) {
            human.is_burning = false;
            add_log(tr("[FIRE] Human stepped into water! Burning extinguished.", "[FIRE] Human da buoc vao nuoc! Lua da bi dap tat."), ImVec4(0.35f, 0.75f, 1.0f, 1.0f));
        }
    } else if (grid[human.pos.x][human.pos.y] == Terrain::Fire) {
        // Fire tiles only ignite non-burning entities (no extra damage to already burning)
        if (!human.is_burning) {
            human.is_burning = true;
            add_log(tr("[FIRE] Human stepped into a blazing fire!", "[FIRE] Human da buoc vao mot o lua thieu dot!"), ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
        }
    }

    for (auto& z : zombies) {
        if (z->hp > 0) {
            if (grid[z->pos.x][z->pos.y] == Terrain::Water) {
                if (z->is_burning) {
                    z->is_burning = false;
                    add_log(tr("[FIRE] " + z->name + " stepped into water! Burning extinguished.", "[FIRE] " + z->name + " da buoc vao nuoc! Lua da bi dap tat."), ImVec4(0.35f, 0.75f, 1.0f, 1.0f));
                }
            } else if (grid[z->pos.x][z->pos.y] == Terrain::Fire) {
                // Fire tiles only ignite non-burning entities (no extra damage to already burning)
                if (!z->is_burning) {
                    z->is_burning = true;
                    add_log(tr("[FIRE] " + z->name + " stepped into a blazing fire!", "[FIRE] " + z->name + " da buoc vao mot o lua thieu dot!"), ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                }
            }
        }
    }

    // REMOVED: Fire proximity spreading from burning entities to adjacent entities.
    // Only entities standing ON Fire tiles get burned, not entities adjacent to burning entities.

    // Immediately destroy any loot sitting on a Fire tile
    check_loot_on_fire();
}

void GameState::check_mine_interactions() {
    if (human.hp > 0 && mine_grid[human.pos.x][human.pos.y] && !mine_deactivated[human.pos.x][human.pos.y]) {
        mine_grid[human.pos.x][human.pos.y] = false;
        add_log("[RADIO] WATCH OUT! Human stepped on a mine. Stand by for detonation!", ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
        queue_explosion(human.pos.x, human.pos.y);
    }
}

// Ice slide logic:
// Called after an entity steps onto an Ice cell.
// Counts consecutive ice cells ahead in the move direction.
// If >= SLIDE_TRIGGER_LENGTH, rolls for a slide.
// On slide: entity moves to the last ice cell in the run.
// If the cell after the last ice cell is a blocker, entity is stunned (turn ends immediately).
// Returns true if a slide occurred (caller should end the entity's turn).
bool GameState::try_ice_slide(bool is_human, size_t zombie_idx, int move_dx, int move_dy, bool& out_stunned) {
    // Guard: zero direction means no movement, nothing to do
    if (move_dx == 0 && move_dy == 0) return false;
    // Guard: zombie index out of range
    if (!is_human && zombie_idx >= zombies.size()) return false;

    Position& pos = is_human ? human.pos : zombies[zombie_idx]->pos;

    // Count consecutive ice cells starting from current position (inclusive)
    int ice_run = 0;
    for (int step = 0; step < GameConstants::Ice::SLIDE_TRIGGER_LENGTH; ++step) {
        int nx = pos.x + move_dx * step;
        int ny = pos.y + move_dy * step;
        if (nx < 0 || nx >= width || ny < 0 || ny >= height) break;
        if (grid[nx][ny] == Terrain::Ice) ice_run++;
        else break;
    }

    if (ice_run < GameConstants::Ice::SLIDE_TRIGGER_LENGTH) return false;

    // Exponential probability: each additional step has decreasing chance.
    // Base chance for the minimum slide (SLIDE_TRIGGER_LENGTH cells) = SLIDE_CHANCE.
    // Each extra step beyond that multiplies by SLIDE_DECAY.
    std::uniform_real_distribution<float> roll(0.0f, 1.0f);

    // Find how far the entity can slide, rolling per step
    int max_steps = width + height;
    Position slide_dest = pos;
    bool has_blocker_after = false;

    for (int step = 1; step <= max_steps; ++step) {
        int nx = pos.x + move_dx * step;
        int ny = pos.y + move_dy * step;

        // Hit map boundary
        if (nx < 0 || nx >= width || ny < 0 || ny >= height) {
            has_blocker_after = true;
            break;
        }

        // Hit non-ice terrain
        if (grid[nx][ny] != Terrain::Ice) {
            if (grid[nx][ny] == Terrain::Wall) has_blocker_after = true;
            break;
        }

        // Check entity blocker
        bool blocked_by_entity = false;
        if (is_human) {
            for (const auto& z : zombies) {
                if (z->hp > 0 && z->pos == Position{nx, ny}) { blocked_by_entity = true; break; }
            }
        } else {
            if (human.hp > 0 && human.pos == Position{nx, ny}) blocked_by_entity = true;
            if (!blocked_by_entity) {
                for (size_t k = 0; k < zombies.size(); ++k) {
                    if (k != zombie_idx && zombies[k]->hp > 0 && zombies[k]->pos == Position{nx, ny}) {
                        blocked_by_entity = true; break;
                    }
                }
            }
        }
        if (blocked_by_entity) {
            has_blocker_after = true;
            break;
        }

        // Exponential probability: first step uses SLIDE_CHANCE, each extra step decays
        // Using higher SLIDE_DECAY (0.75) to increase probability of longer slides
        float step_prob = GameConstants::Ice::SLIDE_CHANCE * std::pow(GameConstants::Ice::SLIDE_DECAY, step - 1);
        if (roll(rng) >= step_prob) break; // Stop here — didn't slide this far

        slide_dest = {nx, ny};
    }

    if (slide_dest == pos) return false; // No actual movement

    // Check blocker right after final destination (for stun)
    if (!has_blocker_after) {
        int after_x = slide_dest.x + move_dx;
        int after_y = slide_dest.y + move_dy;
        if (after_x < 0 || after_x >= width || after_y < 0 || after_y >= height) {
            has_blocker_after = true;
        } else if (grid[after_x][after_y] == Terrain::Wall) {
            has_blocker_after = true;
        } else {
            if (is_human) {
                for (const auto& z : zombies) {
                    if (z->hp > 0 && z->pos == Position{after_x, after_y}) { has_blocker_after = true; break; }
                }
            } else {
                if (human.hp > 0 && human.pos == Position{after_x, after_y}) has_blocker_after = true;
                if (!has_blocker_after) {
                    for (size_t k = 0; k < zombies.size(); ++k) {
                        if (k != zombie_idx && zombies[k]->hp > 0 && zombies[k]->pos == Position{after_x, after_y}) {
                            has_blocker_after = true; break;
                        }
                    }
                }
            }
        }
    }

    std::string entity_name = is_human ? "Human" : zombies[zombie_idx]->name;
    add_log(tr("[ICE] " + entity_name + " slides on ice to (" + std::to_string(slide_dest.x + 1) + ", " + std::to_string(slide_dest.y + 1) + ")!",
               "[BANG] " + entity_name + " truot bang den (" + std::to_string(slide_dest.x + 1) + ", " + std::to_string(slide_dest.y + 1) + ")!"),
            ImVec4(0.7f, 0.9f, 1.0f, 1.0f));

    // Build visual animation path (bounded)
    ice_slide_animation.active = true;
    ice_slide_animation.is_human = is_human;
    ice_slide_animation.zombie_idx = zombie_idx;
    ice_slide_animation.path.clear();
    ice_slide_animation.current_step = 0;
    ice_slide_animation.step_timer = 0.0f;
    {
        Position cur = pos;
        int steps_built = 0;
        while (cur != slide_dest && steps_built < max_steps) {
            ice_slide_animation.path.push_back(cur);
            cur.x += move_dx;
            cur.y += move_dy;
            steps_built++;
        }
        ice_slide_animation.path.push_back(slide_dest);
    }

    // Move entity to final destination immediately (logical position).
    // Animation path is purely visual.
    pos = slide_dest;

    // Apply stun BEFORE check_fire_interactions
    if (has_blocker_after) {
        if (is_human) {
            out_stunned = true;
            human.stamina = 0;
            add_log(tr("[ICE] Human slammed into an obstacle! Turn ends immediately.",
                       "[BANG] Human truot vao vat can! Ket thuc luot ngay lap tuc."),
                    ImVec4(0.6f, 0.85f, 1.0f, 1.0f));
        } else {
            out_stunned = true;
            add_log(tr("[ICE] " + entity_name + " slammed into an obstacle! Action ends.",
                       "[BANG] " + entity_name + " truot vao vat can! Ket thuc hanh dong."),
                    ImVec4(0.6f, 0.85f, 1.0f, 1.0f));
        }
    }

    // Run terrain interactions LAST — these can trigger explosions/kills
    check_fire_interactions();
    // NOTE: mines cannot be placed on Ice tiles, so any mine under ice is always
    // deactivated (mine_deactivated == true). Ice slide destinations are Ice tiles,
    // therefore triggering a mine via ice slide is impossible by construction —
    // no check_mine_interactions needed here for either human or zombie slides.

    return true; // Slide occurred
}

bool GameState::is_blocking_cell(int x, int y) const {
    if (x < 0 || x >= width || y < 0 || y >= height) return true;
    return grid[x][y] == Terrain::Wall ;
}

bool GameState::has_living_entity_at(Position p) const {
    if (human.hp > 0 && human.pos == p) return true;
    for (const auto& z : zombies) {
        if (z->hp > 0 && z->pos == p) return true;
    }
    return false;
}

bool GameState::is_conductive_cell(Position p) const {
    if (p.x < 0 || p.x >= width || p.y < 0 || p.y >= height) return false;
    // Only Water and Ice tiles conduct electricity.
    // An entity standing on Water/Ice also conducts (included via tile check).
    // Entities on Dirt/Forest/Fire are insulators — they do NOT extend the cluster.
    return grid[p.x][p.y] == Terrain::Water || grid[p.x][p.y] == Terrain::Ice;
}

std::vector<Position> GameState::get_conductive_cluster(Position start) const {
    std::vector<Position> cluster;
    if (!is_conductive_cell(start)) return cluster;

    // The result vector doubles as the FIFO queue: identical BFS ordering,
    // with one contiguous visited bitmap and no separately allocated queue.
    std::vector<bool> visited(static_cast<size_t>(width) * height, false);
    const auto index = [this](Position p) {
        return static_cast<size_t>(p.x) * height + p.y;
    };
    cluster.push_back(start);
    visited[index(start)] = true;

    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (size_t head = 0; head < cluster.size(); ++head) {
        const Position cur = cluster[head];
        for (const auto& d : dirs) {
            Position next{cur.x + d[0], cur.y + d[1]};
            if (next.x < 0 || next.x >= width || next.y < 0 || next.y >= height) continue;
            if (visited[index(next)] || !is_conductive_cell(next)) continue;
            visited[index(next)] = true;
            cluster.push_back(next);
        }
    }
    return cluster;
}

void GameState::melt_adjacent_ice(int cx, int cy) {
    const int dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    for (const auto& d : dirs) {
        int nx = cx + d[0], ny = cy + d[1];
        if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;
        if (grid[nx][ny] != Terrain::Ice) continue;
        grid[nx][ny] = Terrain::Water;
        terrain_transitions.push_back({Position{nx, ny}, Terrain::Ice, Terrain::Water, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
        thaw_loot_and_grenades_at({{nx, ny}});
        add_log(tr("[ICE] Heat transfer melted ice at (" + std::to_string(nx + 1) + ", " + std::to_string(ny + 1) + ")!",
                   "[BANG] Truyen nhiet lam tan bang tai (" + std::to_string(nx + 1) + ", " + std::to_string(ny + 1) + ")!"),
                ImVec4(0.5f, 0.85f, 1.0f, 1.0f));
        // Unfreeze any entity standing on the melted cell
        if (human.hp > 0 && human.pos == Position{nx, ny} && human.is_frozen) {
            human.is_frozen = false;
            add_log(tr("[ICE] Ice melted under Human! Unfrozen.", "[BANG] Bang tan duoi chan Nguoi! Giai bang."),
                    ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
        }
        for (auto& z : zombies) {
            if (z->hp > 0 && z->pos == Position{nx, ny} && z->is_frozen) {
                z->is_frozen = false;
                add_log(tr("[ICE] Ice melted under " + z->name + "! Unfrozen.",
                           "[BANG] Bang tan duoi chan " + z->name + "! Giai bang."),
                        ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
            }
        }
    }
}

void GameState::reactivate_mines_at(const std::vector<Position>& cells) {
    for (const auto& p : cells) {
        if (mine_grid[p.x][p.y] && mine_deactivated[p.x][p.y]) {
            mine_deactivated[p.x][p.y] = false;
            add_log(tr("[MINE] Mine at (" + std::to_string(p.x + 1) + ", " + std::to_string(p.y + 1) + ") reactivated by thaw!",
                       "[MIN] Mìn o (" + std::to_string(p.x + 1) + ", " + std::to_string(p.y + 1) + ") hoat dong lai!"),
                    ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
        }
    }
}

std::vector<Position> GameState::get_valid_mine_cells(Position from) const {
    std::vector<Position> result;
    result.reserve(9);
    for (int ddx = -1; ddx <= 1; ++ddx) {
        for (int ddy = -1; ddy <= 1; ++ddy) {
            int nx = from.x + ddx, ny = from.y + ddy;
            if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;
            Terrain t = grid[nx][ny];
            if (t == Terrain::Wall || t == Terrain::Ice) continue;
            if (mine_grid[nx][ny]) continue; // already mined
            // No living entity at that cell (other than the placer itself)
            bool occupied = false;
            if (!(nx == from.x && ny == from.y)) {
                // Check human
                if (human.hp > 0 && human.pos == Position{nx, ny}) occupied = true;
                // Check zombies
                if (!occupied) {
                    for (const auto& z : zombies) {
                        if (z->hp > 0 && z->pos == Position{nx, ny}) { occupied = true; break; }
                    }
                }
            }
            if (!occupied) result.push_back({nx, ny});
        }
    }
    return result;
}
