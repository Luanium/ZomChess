#ifndef TYPES_H
#define TYPES_H

#include <array>
#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>
#include <cstdint>
#include "RaylibCompatTypes.h"

#include "GameConstants.h"

enum class Terrain : std::uint8_t { Dirt, Water, Wall, Fire, Forest, Ice };
enum class InputMode : std::uint8_t { MoveMode, TargetKnife, TargetPistol, TargetShotgun, TargetGrenade, TargetMolotov, TargetWarpBolt, UseIcePick, TargetMine, TargetBait };
enum class ZombieType : std::uint8_t { Clever, Fast, Exploding, Vampire, Sick, Corruptor };
enum class TurnPhase : std::uint8_t { HumanTurn, ZombieAnimating, EnvironmentAnimating };

// Added Bite and Scratch FX
enum class FXType : std::uint8_t { None, Knife, Pistol, Shotgun, Explosion, Molotov, Bite, Scratch, Wind, Rain, DarkCloud, Lightning, Electricity, GrenadeFly, Heatwave, Blizzard, WarpBolt };
enum class GameScene : std::uint8_t { Splash, MainMenu, Playing, MapEditor };

struct Position {
    int x;
    int y;
    bool operator==(const Position& other) const {
        return x == other.x && y == other.y;
    }
};

struct ZombieSpawn {
    Position pos;
    ZombieType type;
};

struct GameConfig {
    int map_width  = GameConstants::Defaults::MAP_WIDTH;
    int map_height = GameConstants::Defaults::MAP_HEIGHT;

    int ratio_wall   = GameConstants::Defaults::CONFIG_RATIO_WALL;
    int ratio_water  = GameConstants::Defaults::CONFIG_RATIO_WATER;
    int ratio_forest = GameConstants::Defaults::CONFIG_RATIO_FOREST;
    int ratio_dirt   = GameConstants::Defaults::CONFIG_RATIO_DIRT;
    int ratio_ice    = GameConstants::Defaults::CONFIG_RATIO_ICE;

    int human_hp      = GameConstants::Difficulty::Medium::HUMAN_HP;
    int initial_stamina = GameConstants::Difficulty::Medium::INITIAL_STAMINA;
    int pistol_ammo   = GameConstants::Difficulty::Medium::PISTOL_AMMO;
    int shotgun_ammo  = GameConstants::Difficulty::Medium::SHOTGUN_AMMO;
    int bait = 0;
    int grenades      = GameConstants::Difficulty::Medium::GRENADES;
    int mines         = GameConstants::Difficulty::Medium::MINES;
    int molotovs      = GameConstants::Difficulty::Medium::MOLOTOVS;
    int warp_charges  = GameConstants::Difficulty::Medium::WARP_CHARGES;
    int turn_limit    = GameConstants::Defaults::TURN_LIMIT;

    int count_normal   = GameConstants::Difficulty::Medium::COUNT_NORMAL;
    int count_fast     = GameConstants::Difficulty::Medium::COUNT_FAST;
    int count_exploding = GameConstants::Difficulty::Medium::COUNT_EXPLODING;
    int count_vampire  = GameConstants::Difficulty::Medium::COUNT_VAMPIRE;
    int count_sick     = GameConstants::Difficulty::Medium::COUNT_SICK;
    int count_corruptor = GameConstants::Difficulty::SliderBounds::COUNT_CORRUPTOR_DEFAULT;

    bool spawn_shield = true;
    bool custom_map_mode = false;
    bool enable_environment = true;
    bool fixed_stamina = false; // If true, stamina each turn = initial_stamina (no random roll)

    // Weather probabilities (must sum to 100)
    int env_prob_clear     = GameConstants::Defaults::ENV_PROB_CLEAR;
    int env_prob_wind      = GameConstants::Defaults::ENV_PROB_WIND;
    int env_prob_rain      = GameConstants::Defaults::ENV_PROB_RAIN;
    int env_prob_clouds    = GameConstants::Defaults::ENV_PROB_CLOUDS;
    int env_prob_lightning = GameConstants::Defaults::ENV_PROB_LIGHTNING;
    int env_prob_heatwave  = GameConstants::Defaults::ENV_PROB_HEATWAVE;  // Nắng nóng gay gắt
    int env_prob_blizzard  = GameConstants::Defaults::ENV_PROB_BLIZZARD;  // Băng giá

    Position custom_human_pos{GameConstants::Defaults::CUSTOM_HUMAN_X, GameConstants::Defaults::CUSTOM_HUMAN_Y};
    bool custom_human_pos_set = false;
    std::vector<ZombieSpawn> custom_zombie_spawns;
    std::vector<std::vector<Terrain>> custom_grid;
};

struct LogLine {
    std::string text;
    ImVec4 color;
    int turn=0;
};

struct GrenadeTimer {
    bool active = false;
    Position pos{0, 0};
    int turns_left = 2;
    bool frozen_under_ice = false; // Bị kẹt dưới băng (ô nước bị đóng băng)
    bool thrown_by_human = true;   // true = human threw it, false = clever zombie threw it
    size_t owner_zombie_idx = 0;   // index in zombies[] if thrown_by_human == false
    int last_fuse_turn = -1; // avoids repeated countdown during the same owner turn
};

struct FireCell {
    Position pos;
    int duration; 
};

// Animation for wind push (entity/item slides smoothly instead of teleporting)
struct WindPushAnim {
    bool is_human = false;
    size_t zombie_idx = 0;   // valid if !is_human && !is_loot && !is_grenade
    bool is_loot = false;
    size_t loot_idx = 0;
    bool is_grenade = false;
    size_t grenade_idx = 0;
    Position from{0,0};
    Position to{0,0};
    float timer = 0.0f;
    float duration = 0.3f;
};

// Animation for ice slide (entity moves step by step)
struct IceSlideAnimation {
    bool active = false;
    bool is_human = false;
    size_t zombie_idx = 0;
    std::vector<Position> path;  // Path of positions to slide through
    int current_step = 0;
    float step_timer = 0.0f;
    float step_duration = GameConstants::Ice::SLIDE_STEP_DURATION;
};

// Animation for terrain transitions (smooth color change)
struct TerrainTransitionAnimation {
    Position pos;
    Terrain from_terrain;
    Terrain to_terrain;
    float timer = 0.0f;
    float max_duration = GameConstants::Ice::TERRAIN_TRANSITION_DURATION;
};

struct VisualFX {
    FXType type = FXType::None;
    float timer = 0.0f;
    float max_duration = 0.35f;
    sf::Vector2f start_p;
    sf::Vector2f end_p;
    std::vector<Position> blast_cells;
    std::vector<Position> extinguished_cells;
    int cx = -1;
    int cy = -1;
    int dx = 0;
    int dy = 0;
    std::string banner_text = "";
    float overlay_intensity = 0.0f;  // For heatwave/blizzard overlay
    int lightning_seed = 0;          // Fixed seed for this strike's zigzag shape
    std::vector<Position> lightning_strikes; // Multiple strike points (cx,cy per strike)
    std::vector<int> lightning_seeds;        // One seed per strike point
    Position warp_origin_before{0,0}; // vị trí gốc trước khi swap (visual only)
    Position warp_dest_before{0,0};   // vị trí đích trước khi swap (visual only)
    // Presentation-only provenance. Never used for rules, RNG or challenge I/O.
    static constexpr int NoActor = -2;
    static constexpr int HumanActor = -1;
    int visual_actor = NoActor;
    Position visual_origin{0,0};
    Position visual_direction{0,0};
    int visual_target = NoActor;
    int visual_damage = 0;
    size_t visual_grenade = static_cast<size_t>(-1);

};

// System for dynamic floating damage/heal numbers
struct FloatingText {
    Position pos;
    int amount; 
    float timer = 1.0f;
    float max_duration = 1.0f;
};

enum class LootType : std::uint8_t {
    Junk,         // Vô dụng
    HealthPotion, // +2 HP
    StaminaPotion,// Stamina về 6
    PistolAmmo,   // +3 đạn pistol
    ShotgunAmmo,  // +1 đạn shotgun
    WarpBolt,     // +1 warp bolt
    Grenade,      // +1 lựu đạn
    Molotov,      // +1 bom xăng
    Mine,         // +1 mìn
    Bait
};

// Counts actual Human pickups, independent of presentation and starting inventory.
struct LootRecord {
    std::array<int,10> counts{};
    int sockStreak=0, bestSockStreak=0, usefulStreak=0, bestUsefulStreak=0;
    void pickup(LootType type){
        ++counts[static_cast<size_t>(type)];
        if(type==LootType::Junk){++sockStreak;usefulStreak=0;}
        else{++usefulStreak;sockStreak=0;}
        bestSockStreak=std::max(bestSockStreak,sockStreak);
        bestUsefulStreak=std::max(bestUsefulStreak,usefulStreak);
    }
    void append(const LootRecord& other){
        for(size_t i=0;i<counts.size();++i)counts[i]+=other.counts[i];
        bestSockStreak=std::max(bestSockStreak,other.bestSockStreak);
        bestUsefulStreak=std::max(bestUsefulStreak,other.bestUsefulStreak);
    }
};
// Presentation-only cue. A pickup has already been resolved by the core.
struct LootPickupFX {
    int actor=VisualFX::HumanActor;
    Position tile{};
    LootType type=LootType::Junk;
    int amount=0;
    float age=0;
    float delay=0;
};
struct LootDrop {
    Position pos;
    LootType type;
    float blink_timer = 0.0f; // Dùng để nhấp nháy "?"
    bool frozen_under_ice = false; // Bị kẹt dưới băng (ô nước bị đóng băng)
};

#endif // TYPES_H
