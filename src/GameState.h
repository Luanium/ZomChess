#ifndef GAMESTATE_H
#define GAMESTATE_H

#include "Types.h"
#include "Entities.h"
#include <vector>
#include <memory>
#include <random>
#include <queue>
#include <deque>

// Forward declaration for AudioManager
class AudioManager;

class GameState {
public:
    GameScene current_scene = GameScene::MainMenu;
    GameConfig active_config;                     
    bool use_vietnamese = false;
    bool human_sick_stamina_penalty = false;
    
    std::string tr(const std::string& en, const std::string& vi) const {
        (void)vi; return en; // canonical event text; translated at presentation
    }
    
    char export_filename[64] = "my_custom_challenge.zom";
    char import_filename[64] = "my_custom_challenge.zom";

    int width = 15;
    int height = 15;
    std::vector<std::vector<Terrain>> grid;
    std::vector<std::vector<bool>> mine_grid;
    std::vector<std::vector<bool>> mine_deactivated;  // Mines frozen under ice and deactivated
    Human human;
    ai::ScentField scent_field;
    std::vector<Position> baits;
    struct BaitFlight { Position from,to; float age=0.f; };
    std::vector<BaitFlight> bait_flights;
    static constexpr float BAIT_FLIGHT_TIME=.65f;
    std::vector<std::unique_ptr<Zombie>> zombies;
    std::vector<FireCell> fire_cells; 

    int turn_limit = 50;
    int current_turn = GameConstants::Logic::INITIAL_TURN;
    InputMode input_mode = InputMode::MoveMode;
    std::vector<GrenadeTimer> active_grenades;
    std::deque<LogLine> logs;
    bool game_over = false;
    bool game_won = false;

    TurnPhase phase = TurnPhase::HumanTurn;
    size_t active_zombie_idx = 0;
    int active_zombie_substep = 0;
    float zombie_action_timer = 0.0f;
    int airstrike_turn=-100, airstrike_boundary=-1, airstrike_calls=0;
    float airstrike_flyover_remaining=0.f;
    Position airstrike_aim{}, airstrike_impact{};
    bool airstrike_impact_pending=false;
    bool call_airstrike();
    bool resolve_airstrike(int boundary);
    int achievement_score() const;
    bool reflex_enabled = true;
    std::vector<bool> reflex_eligible;
    size_t zombie_phase_count = 0; // snapshot of zombies.size() at phase start — newly spawned zombies wait until next phase
    const float ZOMBIE_STEP_DELAY = GameConstants::Timing::ZOMBIE_STEP_DELAY;
    float environment_action_timer = 0.0f;
    const float ENVIRONMENT_STEP_DELAY = GameConstants::Timing::ENVIRONMENT_STEP_DELAY;
    bool dark_cloud_active = false;
    bool blizzard_active = false;  // true from blizzard event until next environment phase
    std::string last_environment_event = "Clear skies";
    // Ambient weather is visual-only and never blocks input/phase advancement.
    FXType ambient_weather = FXType::None;
    int ambient_wind_dx=0, ambient_wind_dy=0;
    int forecast_weather=-1;
    const char* forecast_name() const;
    int forecast_confidence() const;
    void prepare_weather_forecast();
private:
    int pending_weather=-1;
public:

    unsigned visual_generation = 0; // reset presentation tracks at each new game
    VisualFX active_fx;
    VisualFX turn_banner_fx;
    std::vector<VisualFX> attack_animations; 
    std::vector<FloatingText> floating_texts;
    std::vector<LootPickupFX> loot_pickup_fx;
    void reveal_loot(int actor,Position tile,LootType type);
    IceSlideAnimation ice_slide_animation;
    std::vector<WindPushAnim> wind_push_animations;

    // Warp bolt post-animation damage: entities at these positions take 1 HP after FX ends
    // Populated by handle_warp_bolt, drained by the game loop once WarpBolt FX expires.
    std::vector<Position> pending_warp_damage_positions;
    std::vector<TerrainTransitionAnimation> terrain_transitions;

    std::mt19937 rng;
    Terrain editor_selected_terrain = Terrain::Wall;

    struct ExplosionEvent {
        int cx;
        int cy;
        bool is_zombie_exploding;
    };
    std::queue<ExplosionEvent> explosion_queue;

    std::vector<LootDrop> loot_drops; // Loot rơi khi zombie chết

    // Multi-kill tracking (reset each substep)
    int kills_this_turn = 0;
    int record_multi=0, record_damage=0;
    LootRecord record_loot;
    std::string multikill_banner;          // currently displayed banner
    std::string pending_multikill_banner;  // queued until animations finish
    int pending_multikill_count = 0;       // kill count for the pending banner
    float multikill_banner_timer = 0.0f;
    static constexpr float MULTIKILL_BANNER_DURATION = GameConstants::Timing::MULTIKILL_BANNER_DURATION;

    // Audio management
    bool music_enabled = true;
    bool sfx_enabled = true;
    float music_volume = 100.0f;

    GameState();

    void init_game();
    void apply_quick_difficulty(int difficulty_level); 
    int calculate_available_spawn_cells();           
    bool is_zombie_count_valid();                    

    void add_log(const std::string& text, ImVec4 color = ImVec4(0.8f, 0.8f, 0.8f, 1.0f));
    int distance(Position p1, Position p2);
    std::pair<int, int> get_8_direction(int dx, int dy);
    sf::Vector2f getCellCenter(int x, int y, float cellSize, float offset);
    bool is_blocked_by_wall(Position start, Position end) const;
    
    void queue_explosion(int cx, int cy, bool is_zombie_exploding = false);
    void execute_explosion_internal(int cx, int cy, bool is_zombie_exploding);
    void zombie_single_step(size_t idx);
    int action_cost(InputMode mode) const;
    bool can_human_act() const;
    bool handle_board_click(int tx,int ty,float cellSize,float boardOffset);
    void handle_weapon_click(int tx, int ty, float cellSize, float boardOffset);
    void handle_warp_bolt(int dx, int dy);
    void execute_warp_bolt(int actor,int dx,int dy);
    void start_zombie_phase();
    void end_turn_with_banner();
    void advance_frame(float dtSeconds, bool paused = false);
    void start_environment_phase();
    void resolve_environment_turn();
    void finish_environment_phase();
    void update_zombie_logic(float dt);
    void update_environment_logic(float dt);
    void check_victory_conditions();
    void check_fire_interactions();
    void check_mine_interactions();
    void propagate_gradual_forest_fire();
    void set_cell_on_fire(int x, int y, int duration=GameConstants::Defaults::FIRE_DURATION);
    bool is_blocking_cell(int x, int y) const;
    bool has_living_entity_at(Position p) const;
    bool is_conductive_cell(Position p) const;
    std::vector<Position> get_conductive_cluster(Position start) const;
    void apply_windstorm(int dx, int dy);
    void apply_heavy_rain();
    void apply_dark_clouds();
    void apply_lightning_strike();
    void apply_heatwave();   // Nắng nóng gay gắt
    void apply_blizzard();   // Băng giá

    // Melt all ice cells adjacent (8-dir) to a given cell due to heat transfer
    void melt_adjacent_ice(int cx, int cy);
    
    // Reactivate mines that were deactivated by ice freeze
    void reactivate_mines_at(const std::vector<Position>& cells);

    // Returns all valid cells where a mine can be placed from the given position
    // (the cell itself + 8 neighbors, excluding Wall/Ice, occupied cells, already-mined cells)
    std::vector<Position> get_valid_mine_cells(Position from) const;

    // Loot drop system
    void spawn_loot_at(Position pos);
    void check_loot_pickup();
    void clever_zombie_check_loot_pickup(size_t idx); // Clever Zombie loot pickup on its tile
    bool clever_throw_bait(size_t idx);
    bool clever_zombie_use_weapon(size_t idx);         // Clever Zombie weapon action during its turn; returns true if weapon was used
    void spawn_loot_for_newly_dead(); // Gọi sau check_victory_conditions
    // Hủy loot tại các ô trong danh sách (do nổ, sét, lửa, shotgun)
    void destroy_loot_at_cells(const std::vector<Position>& cells);
    // Kiểm tra và hủy loot nếu ô của nó bị chuyển thành lửa
    void check_loot_on_fire();
    // Giải đóng băng loot và grenade khi ô Ice tan thành Water
    void thaw_loot_and_grenades_at(const std::vector<Position>& cells);

    // Ice terrain helpers
    // Returns true if entity slid
    bool try_ice_slide(bool is_human, size_t zombie_idx, int move_dx, int move_dy, bool& out_stunned);
    // Ice Pick: break the ice tile human is standing on (Ice -> Water)
    void use_ice_pick();

    // Audio methods
    void initAudio();
    void playBackgroundMusic(const std::string& track);
    void stopBackgroundMusic();
    void setMusicVolume(float volume);
    void setSfxEnabled(bool enabled);

    struct ImportResult {
        bool file_opened = false;
        bool has_version = false;
        std::string file_version;
        bool version_match = false;
        std::vector<std::string> missing_fields;
        std::vector<std::string> unknown_fields;
        std::vector<std::string> sanity_warnings;
    };

    // String-based serialize/deserialize — works on all platforms including WASM.
    std::string serialize_to_string() const;
    std::string serialize_snapshot() const;
    std::string export_content() const;
    std::string imported_snapshot;
    bool restore_snapshot(const std::string& content);
    bool can_export_snapshot() const;
    void start_imported_game();
    ImportResult analyze_from_string(const std::string& content);
    bool deserialize_from_string(const std::string& content);

#ifndef __EMSCRIPTEN__
    bool export_challenge_file(const std::string& path);
    ImportResult analyze_challenge_file(const std::string& path);
    bool import_challenge_file(const std::string& path);
#endif
};

#endif // GAMESTATE_H
