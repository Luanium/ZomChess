#include "RaylibUiSupport.h"
#include "embedded/guide_txt.h"
#include <algorithm>
#include <sstream>
#ifndef __EMSCRIPTEN__
#include <fstream>
#endif

Color zombieColor(ZombieType t) {
    switch (t) {
        case ZombieType::Fast:       return Color{55, 168, 255, 255};
        case ZombieType::Exploding:  return Color{220, 110, 15, 255};
        case ZombieType::Vampire:    return Color{130, 30, 130, 255};
        case ZombieType::Sick:       return Color{210, 190, 65, 255};
        case ZombieType::Corruptor:  return Color{0, 210, 190, 255};   // teal/cyan — distinct from all others
        default:                     return Color{45, 175, 90, 255};
    }
}

Color terrainColor(Terrain t) {
    switch (t) {
        case Terrain::Wall:   return Color{60, 62, 66, 255};
        case Terrain::Water:  return Color{35, 75, 115, 255};
        case Terrain::Forest: return Color{34, 110, 48, 255};
        case Terrain::Ice:    return Color{160, 210, 240, 255};
        case Terrain::Fire:   return Color{220, 100, 20, 255};
        default:              return Color{105, 60, 35, 255};
    }
}

// Returns the display color for a cell, blending from the old terrain color to
// the new one if a terrain transition animation is currently active on it.
Color terrainTransitionColor(Terrain terrain, const TerrainTransitionAnimation* trans) {
    Color target = terrainColor(terrain);
    if (!trans) return target;
    float progress = trans->timer / trans->max_duration;
    progress = std::max(0.0f, std::min(1.0f, progress));
    Color from = terrainColor(trans->from_terrain);
    return Color{
        (unsigned char)(from.r + progress * (target.r - from.r)),
        (unsigned char)(from.g + progress * (target.g - from.g)),
        (unsigned char)(from.b + progress * (target.b - from.b)),
        255
    };
}

// Returns true and fills outX/outY (grid-space float coords) if a wind push
// animation is active for this entity/item; otherwise returns false.
bool getWindAnimGridPos(const GameState& state, bool isHuman, size_t idx,
                                bool isLoot, size_t lootIdx, bool isGrenade, size_t grenadeIdx,
                                float& outX, float& outY) {
    for (const auto& anim : state.wind_push_animations) {
        bool match = false;
        if (isHuman && anim.is_human) match = true;
        else if (isLoot && anim.is_loot && anim.loot_idx == lootIdx) match = true;
        else if (isGrenade && anim.is_grenade && anim.grenade_idx == grenadeIdx) match = true;
        else if (!isHuman && !isLoot && !isGrenade && !anim.is_human && !anim.is_loot && !anim.is_grenade && anim.zombie_idx == idx) match = true;
        if (!match) continue;
        float t = std::min(1.0f, anim.timer / anim.duration);
        // ease-out for a natural slide
        t = 1.0f - (1.0f - t) * (1.0f - t);
        outX = anim.from.x + (anim.to.x - anim.from.x) * t;
        outY = anim.from.y + (anim.to.y - anim.from.y) * t;
        return true;
    }
    return false;
}

// During WarpBolt FX's early phase, visually keep entities at their pre-swap
// positions so the swap only "appears" to happen once the singularity collapses.
Position getWarpDisplayPos(const GameState& state, Position actualPos) {
    if (state.active_fx.type != FXType::WarpBolt) return actualPos;
    float t = 1.0f - (state.active_fx.timer / state.active_fx.max_duration); // 0 -> 1
    const float SWAP_POINT = 0.5f; // matches DARK_PEAK in the FX render code
    if (t >= SWAP_POINT) return actualPos; // after swap point: show real (already-swapped) position

    Position origin = state.active_fx.warp_origin_before;
    Position dest = state.active_fx.warp_dest_before;
    if (actualPos == origin) return dest;
    if (actualPos == dest) return origin;
    return actualPos;
}

// ── Shared checkbox drawer: bigger box, checkmark style (2 crossing lines) instead of solid fill ──
// Returns true if the box was clicked this frame (caller still owns the toggle logic).
bool drawCheckbox(Vector2 mouse, bool clicked, float x, float y, bool checked, const char* label, int fontSize) {
    const float boxSize = 22.0f;
    Rectangle box = { x, y, boxSize, boxSize };
    DrawRectangleRec(box, Color{35, 35, 38, 255});
    DrawRectangleLinesEx(box, 2, Color{110, 110, 110, 255});
    if (checked) {
        DrawLineEx(Vector2{x + 4, y + 11}, Vector2{x + 9, y + 17}, 3.0f, Color{60, 220, 120, 255});
        DrawLineEx(Vector2{x + 9, y + 17}, Vector2{x + 18, y + 5}, 3.0f, Color{60, 220, 120, 255});
    }
    if (label && label[0]) {
        DrawText(label, (int)(x + boxSize + 8), (int)(y + (boxSize - fontSize) / 2.0f - 1), fontSize, RAYWHITE);
    }
    Rectangle hitArea = { x, y, boxSize + (label && label[0] ? 8 + MeasureText(label, fontSize) : 0), boxSize };
    return clicked && CheckCollisionPointRec(mouse, hitArea);
}

// Parses guide content (same format as assets/guide.txt) from a string.
// Used by both the on-disk loader and the embedded fallback.
//   # Title          -> new section
//   ## Subtitle      -> subsection header inside current section (level 1)
//   - text           -> bullet inside current section (level 2)
//   blank line       -> ignored
static std::vector<GuideSection> parseGuide(const std::string& content) {
    std::vector<GuideSection> sections;
    std::istringstream ss(content);
    std::string line;
    while (std::getline(ss, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        if (line.size() >= 3 && line[0] == '#' && line[1] == '#' && line[2] == ' ') {
            if (!sections.empty())
                sections.back().entries.push_back({line.substr(3), 1});
        } else if (line.size() >= 2 && line[0] == '#' && line[1] == ' ') {
            GuideSection s;
            s.title = line.substr(2);
            sections.push_back(s);
        } else if (line.size() >= 2 && line[0] == '-' && line[1] == ' ') {
            if (!sections.empty())
                sections.back().entries.push_back({line.substr(2), 2});
        }
    }
    return sections;
}

// Loads guide from disk if available (enables hot-reload during development),
// otherwise falls back to the embedded string compiled into the binary.
std::vector<GuideSection> loadGuide(const std::string& path, bool vi) {
    if(vi)return parseGuide(EMBEDDED_GUIDE_VI_TXT);
#ifndef __EMSCRIPTEN__
    std::ifstream f(path);
    if (f.is_open()) {
        std::string content((std::istreambuf_iterator<char>(f)),
                             std::istreambuf_iterator<char>());
        return parseGuide(content);
    }
#endif
    // On WASM (or if file not found): always use the embedded version
    return parseGuide(EMBEDDED_GUIDE_TXT);
}
