#pragma once
#include "GameState.h"

namespace tutorial {
enum class Lesson { Move, Loot, Knife, Guns, Explosives, Ice, IceSlide, Warp, Scent, Weather, Bait, Reflex, Airstrike, Finish, Count };
struct LessonInfo {
    const char* title;
    const char* briefing;
    const char* objective;
    const char* hint;
};
const LessonInfo& info(Lesson lesson);
struct Session {
    bool active=false, complete=false;
    Lesson lesson=Lesson::Move;
    GameConfig savedConfig;
    std::mt19937 savedRng;
    bool savedSurvival=false;
    void start(GameState& state,bool survival);
    void load(GameState& state,Lesson next);
    bool objectiveMet(const GameState& state) const;
    void update(const GameState& state);
    void stop(GameState& state);
};
}
