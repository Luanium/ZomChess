#ifndef GAME_CONSTANTS_H
#define GAME_CONSTANTS_H

namespace GameConstants {

    constexpr const char* GAME_VERSION = "v3.1.1";

    // =========================================================================
    // SECTION 1: MAP GENERATION & BOUNDARIES
    // =========================================================================
    namespace MapGen {
        constexpr float CLUSTER_PROB_WATER = 0.25f;  // Organic water hazard clustering probability
        constexpr float CLUSTER_PROB_FOREST = 0.25f; // Organic forest wood clustering probability
        constexpr float CLUSTER_PROB_WALL = 0.15f;   // Wall obstacle clustering probability

        constexpr int INVALID_RATIO_WALL=10, INVALID_RATIO_WATER=10,
            INVALID_RATIO_FOREST=20, INVALID_RATIO_DIRT=60, INVALID_RATIO_ICE=0;
        // Spawn shielding parameters
        constexpr int HUMAN_SPAWN_ATTEMPTS = 500;
        constexpr int TERRAIN_SEED_ATTEMPTS = 200;
        constexpr int ZOMBIE_SPAWN_ATTEMPTS = 200;
        constexpr int SPAWN_SHIELD_RADIUS = 2;       // 5x5 shield around human spawn location

        // Map dimension limits (used by menu sliders)
        constexpr int MAP_WIDTH_MIN  = 5;
        constexpr int MAP_WIDTH_MAX  = 50;
        constexpr int MAP_HEIGHT_MIN = 5;
        constexpr int MAP_HEIGHT_MAX = 50;
    }

    // =========================================================================
    // SECTION 2: HUMAN & DIFFICULTY CONFIGURATIONS
    // =========================================================================
    namespace Difficulty {
        // Preset Level 0: Easy
        namespace Easy {
            constexpr int HUMAN_HP = 10;
            constexpr int INITIAL_STAMINA = 6;
            constexpr int PISTOL_AMMO = 20;
            constexpr int SHOTGUN_AMMO = 10;
            constexpr int GRENADES = 5;
            constexpr int MINES = 4;
            constexpr int MOLOTOVS = 4;
            constexpr int WARP_CHARGES = 3; 
            constexpr int COUNT_NORMAL = 5;
            constexpr int COUNT_FAST = 2;
            constexpr int COUNT_EXPLODING = 1;
            constexpr int COUNT_VAMPIRE = 1;
            constexpr int COUNT_SICK = 1;
            constexpr int COUNT_CORRUPTOR = 0;
            constexpr int TURN_LIMIT = 50;

            // Terrain ratios (sum = 100)
            constexpr int RATIO_DIRT    = 60;
            constexpr int RATIO_WALL    = 8;
            constexpr int RATIO_WATER   = 10;
            constexpr int RATIO_FOREST  = 18;
            constexpr int RATIO_ICE     = 4;

            // Weather probabilities (sum = 100)
            constexpr int ENV_PROB_CLEAR     = 60;
            constexpr int ENV_PROB_WIND      = 14;
            constexpr int ENV_PROB_RAIN      = 12;
            constexpr int ENV_PROB_CLOUDS    = 4;
            constexpr int ENV_PROB_LIGHTNING = 4;
            constexpr int ENV_PROB_HEATWAVE  = 3;
            constexpr int ENV_PROB_BLIZZARD  = 3;
        }

        // Preset Level 1: Medium (Default)
        namespace Medium {
            constexpr int HUMAN_HP = 7;
            constexpr int INITIAL_STAMINA = 5;
            constexpr int PISTOL_AMMO = 15;
            constexpr int SHOTGUN_AMMO = 8;
            constexpr int GRENADES = 4;
            constexpr int MINES = 3;
            constexpr int MOLOTOVS = 3;
            constexpr int WARP_CHARGES = 2; 
            constexpr int COUNT_NORMAL = 7;
            constexpr int COUNT_FAST = 4;
            constexpr int COUNT_EXPLODING = 3;
            constexpr int COUNT_VAMPIRE = 2;
            constexpr int COUNT_SICK = 2;
            constexpr int COUNT_CORRUPTOR = 1;
            constexpr int TURN_LIMIT = 40;

            // Terrain ratios (sum = 100)
            constexpr int RATIO_DIRT    = 52;
            constexpr int RATIO_WALL    = 10;
            constexpr int RATIO_WATER   = 12;
            constexpr int RATIO_FOREST  = 18;
            constexpr int RATIO_ICE     = 8;

            // Weather probabilities (sum = 100)
            constexpr int ENV_PROB_CLEAR     = 50;
            constexpr int ENV_PROB_WIND      = 14;
            constexpr int ENV_PROB_RAIN      = 12;
            constexpr int ENV_PROB_CLOUDS    = 4;
            constexpr int ENV_PROB_LIGHTNING = 8;
            constexpr int ENV_PROB_HEATWAVE  = 6;
            constexpr int ENV_PROB_BLIZZARD  = 6;
        }

        // Preset Level 2: Hard
        namespace Hard {
            constexpr int HUMAN_HP = 3;
            constexpr int INITIAL_STAMINA = 4;
            constexpr int PISTOL_AMMO = 10;
            constexpr int SHOTGUN_AMMO = 6;
            constexpr int GRENADES = 3;
            constexpr int MINES = 2;
            constexpr int MOLOTOVS = 3;
            constexpr int WARP_CHARGES = 1; 
            constexpr int COUNT_NORMAL = 9;
            constexpr int COUNT_FAST = 4;
            constexpr int COUNT_EXPLODING = 4;
            constexpr int COUNT_VAMPIRE = 3;
            constexpr int COUNT_SICK = 2;
            constexpr int COUNT_CORRUPTOR = 2;
            constexpr int TURN_LIMIT = 30;

            // Terrain ratios (sum = 100)
            constexpr int RATIO_DIRT    = 42;
            constexpr int RATIO_WALL    = 13;
            constexpr int RATIO_WATER   = 14;
            constexpr int RATIO_FOREST  = 16;
            constexpr int RATIO_ICE     = 15;

            // Weather probabilities (sum = 100)
            constexpr int ENV_PROB_CLEAR     = 38;
            constexpr int ENV_PROB_WIND      = 14;
            constexpr int ENV_PROB_RAIN      = 12;
            constexpr int ENV_PROB_CLOUDS    = 6;
            constexpr int ENV_PROB_LIGHTNING = 12;
            constexpr int ENV_PROB_HEATWAVE  = 9;
            constexpr int ENV_PROB_BLIZZARD  = 9;
        }

        // Preset Level 3: Unfair
        namespace Unfair {
            constexpr int HUMAN_HP = 1;
            constexpr int INITIAL_STAMINA = 6;
            constexpr int PISTOL_AMMO = 4;
            constexpr int SHOTGUN_AMMO = 3;
            constexpr int GRENADES = 1;
            constexpr int MINES = 1;
            constexpr int MOLOTOVS = 1;
            constexpr int WARP_CHARGES = 0; 
            constexpr int COUNT_NORMAL = 8;
            constexpr int COUNT_FAST = 4;
            constexpr int COUNT_EXPLODING = 6;
            constexpr int COUNT_VAMPIRE = 3;
            constexpr int COUNT_SICK = 3;
            constexpr int COUNT_CORRUPTOR = 3;
            constexpr int TURN_LIMIT = 20;

            // Terrain ratios (sum = 100)
            constexpr int RATIO_DIRT    = 32;
            constexpr int RATIO_WALL    = 15;
            constexpr int RATIO_WATER   = 16;
            constexpr int RATIO_FOREST  = 14;
            constexpr int RATIO_ICE     = 23;

            // Weather probabilities (sum = 100)
            constexpr int ENV_PROB_CLEAR     = 22;
            constexpr int ENV_PROB_WIND      = 14;
            constexpr int ENV_PROB_RAIN      = 12;
            constexpr int ENV_PROB_CLOUDS    = 6;
            constexpr int ENV_PROB_LIGHTNING = 16;
            constexpr int ENV_PROB_HEATWAVE  = 15;
            constexpr int ENV_PROB_BLIZZARD  = 15;
        }

        // Slider bounds for custom configuration in the menu
        namespace SliderBounds {
            // Map dimensions
            constexpr int MAP_WIDTH_MIN        = 10;
            constexpr int MAP_WIDTH_MAX        = 20;
            constexpr int MAP_HEIGHT_MIN       = 10;
            constexpr int MAP_HEIGHT_MAX       = 20;

            // Human stats
            constexpr int HUMAN_HP_MIN         = 1;
            constexpr int HUMAN_HP_MAX         = 20;
            constexpr int INITIAL_STAMINA_MIN  = 1;
            constexpr int INITIAL_STAMINA_MAX  = 6;
            constexpr int PISTOL_AMMO_MIN      = 0;
            constexpr int PISTOL_AMMO_MAX      = 50;
            constexpr int SHOTGUN_AMMO_MIN     = 0;
            constexpr int SHOTGUN_AMMO_MAX     = 50;
            constexpr int GRENADES_MIN         = 0;
            constexpr int GRENADES_MAX         = 20;
            constexpr int MINES_MIN            = 0;
            constexpr int MINES_MAX            = 20;
            constexpr int MOLOTOVS_MIN         = 0;
            constexpr int MOLOTOVS_MAX         = 20;
            constexpr int WARP_CHARGES_MIN     = 0;
            constexpr int WARP_CHARGES_MAX     = 5;
            constexpr int TURN_LIMIT_MIN       = 1;
            constexpr int TURN_LIMIT_MAX       = 100;

            // Zombie counts
            constexpr int COUNT_CLEVER_MAX     = 50;
            constexpr int COUNT_FAST_MAX       = 50;
            constexpr int COUNT_EXPLODING_MAX  = 50;
            constexpr int COUNT_VAMPIRE_MAX    = 50;
            constexpr int COUNT_SICK_MAX       = 50;
            constexpr int COUNT_CORRUPTOR_MAX  = 50;
            constexpr int COUNT_CORRUPTOR_DEFAULT = 1;
            constexpr int COUNT_NORMAL_MAX     = COUNT_CLEVER_MAX; // alias for compatibility
        }
    }

    // =========================================================================
    // SECTION 3: WEAPONS & COMBAT LOGIC
    // =========================================================================
    namespace Weapons {
        constexpr int MINE_STAMINA_COST = 1;
        constexpr int MOLOTOV_IMPACT_DAMAGE = 1;
        constexpr int WARP_RIFT_DAMAGE = 1;
        constexpr int SHOTGUN_KNOCKBACK_DAMAGE = 1;
        constexpr int BLAST_WATER_RADIUS_REDUCTION = 1;
        constexpr int BLAST_WALL_BREAK_RADIUS = 1;
        // Knife / Blade parameters
        constexpr int KNIFE_STAMINA_COST = 1;
        constexpr int KNIFE_DAMAGE = 1;
        constexpr int KNIFE_RANGE = 1;

        // Pistol parameters
        constexpr int PISTOL_STAMINA_COST = 1;
        constexpr int PISTOL_DAMAGE = 1;
        constexpr int PISTOL_RANGE = 50;
        constexpr double PISTOL_ACCURACY_LAMBDA = 9.876543210;

        // Shotgun parameters
        constexpr int SHOTGUN_STAMINA_COST = 1;
        constexpr int SHOTGUN_DAMAGE = 1;
        constexpr int SHOTGUN_RANGE = 3; // straightforward step range
        constexpr int SHOTGUN_WALL_IMPACT_DAMAGE = 1; // self damage when blasting wall adjacent to you

        // Warp Bolt (teleport swap tool) parameters
        constexpr int WARP_BOLT_STAMINA_COST = 1;

        // Grenade parameters
        constexpr int GRENADE_STAMINA_COST = 1;
        constexpr int GRENADE_FUSE_TURNS = 1;
        constexpr int GRENADE_MIN_STEPS = 1;
        constexpr int GRENADE_MAX_STEPS = 6;

        // Molotov parameters
        constexpr int MOLOTOV_STAMINA_COST = 1;
        constexpr int MOLOTOV_FIRE_DURATION = 2;
        constexpr int MOLOTOV_MIN_STEPS = 1;
        constexpr int MOLOTOV_MAX_STEPS = 6;

        // Claymore Mine parameters
        // Mines use the same blast as a non-Exploder grenade.

        // Ice Pick parameters
        constexpr int ICE_PICK_STAMINA_COST_NORMAL = 1;  // Stamina cost when not frozen
        constexpr int ICE_PICK_STAMINA_COST_FROZEN = 2;  // Stamina cost when frozen

        // Explosion damage tiers (center, mid ring, outer ring)
        constexpr int EXPLOSION_CENTER_DAMAGE = 3;
        constexpr int EXPLOSION_MID_DAMAGE    = 2;
        constexpr int EXPLOSION_OUTER_DAMAGE  = 1;
        constexpr int EXPLOSION_IMPACT_DAMAGE = 1; // extra damage when blast pushes entity into obstacle

        // Grenade blast radius when thrown by human vs zombie exploder
        constexpr int GRENADE_HUMAN_RADIUS   = 2;
        constexpr int GRENADE_ZOMBIE_RADIUS  = 1;
    }

    // =========================================================================
    // SECTION 4: ZOMBIE ARCHETYPES & AI STATS
    // =========================================================================
    namespace Zombies {
        // Base health for different classes (when spawned organically)
        constexpr int BASE_HP_NORMAL = 2;
        constexpr int BASE_HP_FAST = 2;
        constexpr int BASE_HP_EXPLODING = 3;
        constexpr int BASE_HP_VAMPIRE = 4;
        constexpr int BASE_HP_SICK = 2;
        constexpr int BASE_HP_CORRUPTOR = 1;

        // Utility of ranged attacks versus conserving ammo / following scent.
        constexpr double CLEVER_MIN_WEAPON_SCORE = .55;
        constexpr double CLEVER_FRIENDLY_DAMAGE_COST = .75;
        constexpr double CLEVER_SELF_DAMAGE_COST = 2.;
        constexpr double CLEVER_DELAYED_BLAST_WEIGHT = .65;
        constexpr double CLEVER_MAX_FATAL_THROW_RISK = .18;
        constexpr double CLEVER_BURN_BONUS = .65;
        constexpr double CLEVER_LETHAL_BONUS = 2.;
        constexpr double CLEVER_MELEE_RESERVE = .55;
        constexpr double CLEVER_KNOCKBACK_BONUS = .20;
        constexpr double CLEVER_MINE_APPROACH_SCORE = .70;
        constexpr double CLEVER_MINE_DIRECT_BONUS = .20;
        constexpr int CLEVER_MINE_TARGET_DISTANCE = 2;
        constexpr double CLEVER_MIN_SCENT = .00001;
        constexpr int INFECTION_TURN_DIVISOR = 2;
        // Movement
        constexpr int MOVES_PER_TURN_NORMAL = 1;
        constexpr int MOVES_PER_TURN_FAST = 2;

        // Combat actions
        constexpr int BITE_DAMAGE = 2;
        constexpr int BITE_WATER_DAMAGE = 1;
        constexpr int SCRATCH_DAMAGE = 1;
        constexpr int SCRATCH_WATER_DAMAGE = 0;

        // Vampire passive heal
        constexpr int VAMPIRE_HEAL_PER_DAMAGE = 1;

        // Exploding Zombie explosion parameters
        // Exploder blast radius: Weapons::GRENADE_ZOMBIE_RADIUS.

        // Frozen turns when hit by blizzard
        // Frozen zombies thaw when the ice melts; there is no turn countdown.

        // Collision damage (zombie pushed into another entity)
        constexpr int COLLISION_DAMAGE = 1;
    }

    // =========================================================================
    // SECTION 5: WATER MOVEMENT & TERRAIN PENALTIES
    // =========================================================================
    namespace TerrainPenalties {
        constexpr int LAND_MOVEMENT_COST = 1;
        constexpr int BURN_DAMAGE = 1;
        constexpr int WATER_MOVES_MAX_SPRINTER = 1;  // sprinters max moves per turn capped to 1 in water
        constexpr int WATER_MOVEMENT_COST = 2;       // stamina cost to move into water
        constexpr int FREEZE_BREAK_STAMINA_COST = 2; // stamina cost for human to break free from ice freeze
    }

    // =========================================================================
    // SECTION 5b: ICE TERRAIN
    // =========================================================================
    namespace Ice {
        // Number of consecutive ice cells required to trigger a slide
        constexpr int SLIDE_TRIGGER_LENGTH = 2;
        // Probability of sliding when entering ice with >= SLIDE_TRIGGER_LENGTH consecutive ice ahead
        constexpr float SLIDE_CHANCE = 0.5f;
        // Probability multiplier per extra step beyond the minimum slide length
        constexpr float SLIDE_DECAY = 0.75f;
        // Duration of each visual step in the ice slide animation (seconds)
        constexpr float SLIDE_STEP_DURATION = 0.1f;
        // Duration of terrain transition animation (seconds)
        constexpr float TERRAIN_TRANSITION_DURATION = 0.8f;
    }

    // =========================================================================
    // SECTION 6: ENVIRONMENTAL STIMULI & EVENTS
    // =========================================================================
    namespace Environment {
        constexpr double FORECAST_ACCURACY = .90;
        constexpr float LIGHTNING_EXTRA_STRIKE_CHANCE = .75f;
        constexpr int WEATHER_KIND_COUNT = 7;
        // Flood transition chances
        constexpr float RAIN_FLOOD_THRESHOLD_WATER_ADJACENT = 0.30f;
        constexpr float RAIN_FLOOD_THRESHOLD_ISOLATED = 0.10f;
        // Rain: forest spread to adjacent dirt
        constexpr float RAIN_FOREST_SPREAD_CHANCE = 0.12f;

        // Lightning strikes
        constexpr double LIGHTNING_WEIGHT_DEFAULT = 1.0;
        constexpr double LIGHTNING_WEIGHT_WATER = 4.0;
        constexpr double LIGHTNING_WEIGHT_ENTITY = 2.0;
        constexpr int LIGHTNING_HP_DAMAGE = 1;

        // Heatwave (nắng nóng gay gắt)
        // Chance a water cell evaporates (base, before neighbor penalty)
        constexpr float HEATWAVE_WATER_EVAPORATE_BASE = 1.0f; // 100% if isolated
        // Chance a forest cell dies (drought)
        constexpr float HEATWAVE_FOREST_DROUGHT_CHANCE = 0.15f;

        // Blizzard (băng giá)
        // Chance a water cell freezes (triggers connected-component freeze)
        constexpr float BLIZZARD_FREEZE_CHANCE = 0.25f;
    }

    // =========================================================================
    // SECTION 7: GAMEPLAY TIMING & DELAYS
    // =========================================================================
    namespace Timing {
        constexpr float ZOMBIE_ATTACK_DELAY = .20f;
        constexpr float FX_WARP_DURATION = 2.4f;
        constexpr float FX_TURN_END_DURATION = 1.f;
        constexpr float WIND_PUSH_DURATION = 3.f;
        constexpr float MIN_ZOMBIE_STEP_DELAY = .05f;
        constexpr float MULTIKILL_BANNER_DURATION = 2.5f;
        // Zombie phase timing
        constexpr float ZOMBIE_STEP_DELAY = 0.35f;  // Delay between zombie steps

        // Environment phase timing
        constexpr float ENVIRONMENT_STEP_DELAY = 0.9f;  // Delay between environment events

        // FX durations
        constexpr float FX_TURN_BANNER_DURATION = 1.5f;
        constexpr float FX_ACTIVE_DURATION = 0.35f;
        constexpr float FX_EXPLOSION_DURATION = 2.0f;
        constexpr float FX_KNIFE_DURATION = 0.35f;
        constexpr float FX_PISTOL_DURATION = 0.45f;
        constexpr float FX_SHOTGUN_DURATION = 0.65f;
        constexpr float FX_GRENADE_FLY_DURATION = 0.5f;
        constexpr float FX_MOLOTOV_DURATION = 0.5f;
        constexpr float FX_BITE_DURATION = 0.5f;
        constexpr float FX_LIGHTNING_DURATION = 3.6f;
        constexpr float FX_RAIN_DURATION = 3.2f;
        constexpr float FX_WIND_DURATION = 3.2f;
        constexpr float FX_DARK_CLOUD_DURATION = 1.6f;
        constexpr float FX_HEATWAVE_DURATION = 3.2f;
        constexpr float FX_BLIZZARD_DURATION = 3.2f;
    }

    // =========================================================================
    // SECTION 8: GAME CONFIGURATION DEFAULTS
    // =========================================================================
    namespace Defaults {
        // Map configuration
        constexpr int MAP_WIDTH = 15;
        constexpr int MAP_HEIGHT = 15;
        constexpr int VIEW_CELLS = 15;  // Number of cells visible in the viewport

        // Terrain ratios (sum = 100%) — used as fallback when config is invalid
        constexpr int RATIO_WALL   = 10;
        constexpr int RATIO_WATER  = 10;
        constexpr int RATIO_FOREST = 15;
        constexpr int RATIO_DIRT   = 60;
        constexpr int RATIO_ICE    = 5;

        // GameConfig default terrain ratios (initial values in Types.h)
        constexpr int CONFIG_RATIO_DIRT   = 55;
        constexpr int CONFIG_RATIO_WALL   = 10;
        constexpr int CONFIG_RATIO_WATER  = 10;
        constexpr int CONFIG_RATIO_FOREST = 15;
        constexpr int CONFIG_RATIO_ICE    = 10;

        // Turn limit
        constexpr int TURN_LIMIT = 20;

        // Human spawn position (default for custom maps)
        constexpr int CUSTOM_HUMAN_X = 8;
        constexpr int CUSTOM_HUMAN_Y = 8;

        // Environment probabilities (sum = 100%) — used as fallback when config is invalid
        constexpr int ENV_PROB_CLEAR     = 50;
        constexpr int ENV_PROB_WIND      = 14;
        constexpr int ENV_PROB_RAIN      = 12;
        constexpr int ENV_PROB_CLOUDS    = 4;
        constexpr int ENV_PROB_LIGHTNING = 8;
        constexpr int ENV_PROB_HEATWAVE  = 6;
        constexpr int ENV_PROB_BLIZZARD  = 6;

        // Human default stats (fallback when not set by difficulty)
        constexpr int HUMAN_DEFAULT_HP           = 6;
        constexpr int HUMAN_DEFAULT_STAMINA      = 6;
        constexpr int HUMAN_DEFAULT_PISTOL_AMMO  = 15;
        constexpr int HUMAN_DEFAULT_SHOTGUN_AMMO = 8;
        constexpr int HUMAN_DEFAULT_GRENADES     = 5;
        constexpr int HUMAN_DEFAULT_MINES        = 5;
        constexpr int HUMAN_DEFAULT_MOLOTOVS     = 5;
        constexpr int HUMAN_DEFAULT_WARP_AMMO    = 2;

        // Fire duration (in turns)
        constexpr int FIRE_DURATION = 2;

        // Stamina regen range (rolled each turn)
        constexpr int STAMINA_REGEN_MIN = 1;
        constexpr int STAMINA_REGEN_MAX = 6;

        // Loot system
        constexpr int LOOT_HP_POTION_AMOUNT      = 2;   // HP restored by health potion
        constexpr int LOOT_STAMINA_RESTORE       = 6;   // Stamina restored by stamina potion
        constexpr int LOOT_PISTOL_AMMO_AMOUNT    = 3;   // Pistol ammo gained from loot
        constexpr int LOOT_SHOTGUN_AMMO_AMOUNT   = 1;   // Shotgun ammo gained from loot


    }

    // Actual cumulative thresholds, per mille (roll 0..999).
    namespace Loot {
        constexpr int ROLL_SCALE = 1000;
        constexpr int JUNK_END = 750;
        constexpr int PISTOL_END = 800;
        constexpr int STAMINA_END = 850;
        constexpr int HEALTH_END = 890;
        constexpr int SHOTGUN_END = 930;
        constexpr int GRENADE_END = 960;
        constexpr int MOLOTOV_END = 980;
        constexpr int MINE_END = 995;
        constexpr int EQUIPMENT_AMOUNT = 1;
        static_assert(0<=JUNK_END && JUNK_END<=PISTOL_END && PISTOL_END<=STAMINA_END &&
            STAMINA_END<=HEALTH_END && HEALTH_END<=SHOTGUN_END && SHOTGUN_END<=GRENADE_END &&
            GRENADE_END<=MOLOTOV_END && MOLOTOV_END<=MINE_END && MINE_END<=ROLL_SCALE);
    }

    namespace Scent {
        constexpr double DECAY = .94;
        constexpr double WALL_TRANSMISSION = .08;
        constexpr double WALL_FACE_SAMPLING = .80;
        constexpr double REVISIT_PENALTY = 3.;
        constexpr int RESET_DISTANCE = 3;
        constexpr int DIFFUSION_BASE_ITERATIONS = 80;
        constexpr int DIFFUSION_ITERATIONS_PER_DIMENSION = 4;
    }

    namespace Presentation {
        constexpr float CELL_SIZE = 40.f;
        constexpr float BOARD_OFFSET = 20.f;
        constexpr double HUMAN_STEP_SECONDS = .24;
        constexpr double ZOMBIE_STEP_SECONDS = .18;
        constexpr float MELEE_LUNGE = 12.f;
        constexpr int AMBIENT_RAIN_DROPS = 100;
        constexpr int AMBIENT_WIND_STREAKS = 25;
        constexpr int AMBIENT_SNOW_FLAKES = 60;
        constexpr int AMBIENT_ALPHA = 74;
        constexpr float LOOT_REVEAL_DURATION = 1.15f;
        constexpr float LOOT_REVEAL_STAGGER = LOOT_REVEAL_DURATION;
        constexpr float LOOT_REVEAL_ICON_SIZE = 22.f;
        constexpr float LOOT_REVEAL_RISE = 25.f;
        constexpr float EQUIPMENT_ICON_SIZE = 11.f;
        constexpr float EQUIPMENT_HELD_SIZE = 15.f;
        constexpr int LOG_MAX_LINES = 100;
    }

    namespace Bot {
        constexpr int DEFAULT_GAMES = 100;
        constexpr unsigned DEFAULT_SEED = 42;
        constexpr int MAX_ACTIONS = 20000;
        constexpr float FRAME_STEP = .10f;
        constexpr int MAX_SETTLE_FRAMES = 20000;
        constexpr double RISK_RADIUS = 3.;
        constexpr double RISK_WEIGHT = 5.;
        constexpr double LOOT_WEIGHT = 2.;
        constexpr double VISIT_PENALTY = .35;
        constexpr double FIRE_PENALTY = 14.;
        constexpr double ICE_PENALTY = 3.;
        constexpr double FAST_EXTRA_REACH = 1.;
        constexpr double EXPLODER_RISK_MULTIPLIER = 1.4;
        constexpr double ACTIVE_MINE_RISK = 100.;
        constexpr double LIVE_GRENADE_RISK = 20.;
        constexpr double LIGHTNING_WATER_RISK = 2.;
        constexpr double BLIZZARD_WATER_RISK = 3.;
        constexpr double KNIFE_SCORE = 11., KNIFE_KILL_BONUS=7., KNIFE_EXPLODER_PENALTY=11.;
        constexpr double APPROACH_SCORE = 1.5, PICKUP_SCORE=5., EXTINGUISH_SCORE=18.;
        constexpr double PISTOL_SCORE=10., SHOTGUN_TARGET_SCORE=5., SHOTGUN_CONE_SCORE=3., SHOTGUN_BASE_SCORE=5.;
        constexpr double THROW_SELF_RISK=12., GRENADE_TARGET_SCORE=6., MOLOTOV_TARGET_SCORE=12.;
        constexpr double WARP_RISK_THRESHOLD=5., WARP_RISK_WEIGHT=2., WARP_COST_SCORE=5.;
        constexpr double MINE_SCORE=4., FROZEN_ESCAPE_SCORE=100., ICE_PICK_SCORE=2.;
        constexpr int MINE_MIN_STAMINA=3;
        constexpr double EXPLORE_SCORE=1., EXPLORE_MAX_RISK=1.;

    }

    // SECTION 9: SPECIAL STATUS / COLLISION RULES
    namespace Logic {
        constexpr int INITIAL_TURN = 1;
        constexpr int HUMAN_SICK_ZOMBIA_STAMINA_PENALTY = 1;
        // A blocked shotgun recoil / collision is one damage source.
        constexpr int SHOTGUN_RECOIL_DAMAGE = Weapons::SHOTGUN_WALL_IMPACT_DAMAGE;
        constexpr int HUMAN_RECOIL_BLOCKED_DAMAGE = Weapons::SHOTGUN_KNOCKBACK_DAMAGE;
        constexpr int HUMAN_ZOMBIE_COLLISION_DAMAGE = Weapons::SHOTGUN_KNOCKBACK_DAMAGE;
    }

}

#endif // GAME_CONSTANTS_H
