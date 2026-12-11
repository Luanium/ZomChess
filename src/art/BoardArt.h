#pragma once
#include "raylib.h"
#include "Types.h"
#include "ActorMotion.h"
#include <array>
#include <cstdint>
#include <string_view>

namespace art {
// Semantic identifiers, independent of atlas layout and gameplay enum values.
enum class Sprite : std::uint8_t {
    Human, Clever, Fast, Exploder, Vampire, Sick, Corruptor,
    Dirt, Water, Wall, Fire, Forest, Ice,
    Mystery, Grenade, Mine, Molotov, Warp, Pistol, Shotgun, Knife, IcePick, Move,
    Health, Stamina, PistolAmmo, ShotgunAmmo, Junk, Bait, Airstrike, Reflex, Burned, Frozen, Paralyzed, WeatherClear, WeatherWind, WeatherRain, WeatherCloud, WeatherLightning, WeatherHeat, WeatherSnow, WeatherUnknown, Count
};
constexpr int PixelSize = 16;
constexpr int Frames = 3;
struct Canvas {
    std::array<Color, PixelSize * PixelSize> pixels{};
    void dot(int x, int y, Color c);
    void rect(int x, int y, int w, int h, Color c);
    void line(int x, int y, int x2, int y2, Color c);
};
struct Palette {
    Color ink, highlight, metal, skin, human, accent;
    std::array<Color,6> zombie;
    std::array<Color,6> terrain;
    Color gold, flame, frost, shock, blood;
};
using ActorPainter = void (*)(Canvas&, Sprite, Facing, Pose, int, const Palette&);
using Painter = void (*)(Canvas&, Sprite, int, const Palette&);
struct Motion {
    double idleFps=2, activeFps=7, terrainFps=3, itemFps=4;
    float idleLift=2;
    int burstParticles=9;
    float meleeLunge=GameConstants::Presentation::MELEE_LUNGE;
    double humanStepSeconds=GameConstants::Presentation::HUMAN_STEP_SECONDS, zombieStepSeconds=GameConstants::Presentation::ZOMBIE_STEP_SECONDS;
};
struct Style {
    std::string_view name;
    Palette palette;
    Painter paint;
    ActorPainter paintActor;
    Motion motion{};
};
const Style& style(std::string_view name = "contrast");
const Style& nextStyle(std::string_view name);
Sprite zombie(ZombieType type);
Sprite terrain(Terrain type);
Sprite loot(LootType type);
std::uint32_t visualHash(int x, int y, unsigned salt = 0);

// One point-filtered runtime atlas. No file I/O, no gameplay RNG, no per-frame
// texture allocation. Replacing a style only requires a new Palette/Painter.
class BoardArt {
public:
    BoardArt() = default;
    BoardArt(const BoardArt&) = delete;
    BoardArt& operator=(const BoardArt&) = delete;
    ~BoardArt();
    bool init(const Style& style);
    void release();
    const Palette& palette() const { return current->palette; }
    const Motion& motion() const { return current->motion; }
    std::string_view name() const { return current->name; }
    void draw(Sprite sprite, Rectangle destination, int frame = 0, Color tint = WHITE, float rotation = 0) const;
    void drawActor(Sprite sprite, Rectangle destination, Facing facing, Pose pose, int frame, Color tint=WHITE) const;
    void tile(Terrain type, Rectangle destination, int x, int y, double time,
              const TerrainTransitionAnimation* transition = nullptr) const;
    void actor(Sprite sprite, Rectangle bounds, double time, unsigned seed,
               bool active, bool burning, bool frozen, bool paralyzed, ActorSample sample = {}) const;
    void item(Sprite sprite, Rectangle bounds, double time, unsigned seed, bool frozen = false) const;
    void burst(Vector2 center, float progress, Color color, unsigned seed, float radius = 18) const;
    void corners(Rectangle bounds, Color color, float length = 6) const;
private:
    Texture2D texture{};
    const Style* current = &art::style();
};
} // namespace art
