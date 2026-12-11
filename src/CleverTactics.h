#pragma once
#include "GameState.h"

namespace ai {
enum class CleverWeapon { None, Pistol, Shotgun, Grenade, Molotov, Mine, Warp };
struct CleverAction {
    CleverWeapon weapon=CleverWeapon::None;
    Position direction{};
    Position mineTile{};
    double score=0;
};
// Shared footprint: tactical scoring and the actual Clever shotgun action
// must use exactly the same geometry.
std::vector<Position> shotgunCells(const GameState& s,Position origin,Position direction);
CleverAction chooseCleverAction(GameState& s,size_t idx);
}
