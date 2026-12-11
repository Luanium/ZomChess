#pragma once

// Shared dependencies for GameState implementation modules.
#define _USE_MATH_DEFINES
#include "GameState.h"
#include "GameConstants.h"
#include "GameAudio.h"
#include <cmath>
#ifndef __EMSCRIPTEN__
#include <fstream>
#endif
#include <algorithm>
#include <iostream>
#include <sstream>
#include <map>
#include <queue>
#include <unordered_map>
#include <cctype>

// Use the same audio dispatch as the pre-refactor GameState translation unit.
static inline void sfx(const std::string& name) {
    AudioManager::getInstance().playSound(name);
}

