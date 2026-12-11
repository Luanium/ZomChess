#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <sstream>
#include <chrono>

void RaylibApp::handlePlayingInput() {
            if(mouseClicked && !showGuide && !showConfirmReturnHub && !showConfirmExitGame &&
               CheckCollisionPointRec(mouse,snapshotBtn) && state.can_export_snapshot()){
                const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
                const std::string name="ZomChess_turn"+std::to_string(state.current_turn)+"_"+std::to_string(stamp)+".zom";
#ifndef __EMSCRIPTEN__
                saveBrowser.open(FileBrowser::Mode::Save,name);
                mouseClicked=false;
                return;
#else
                const auto content=state.serialize_snapshot();
                js_download_text(name.c_str(),content.c_str());
                state.add_log("Snapshot downloaded.",ImVec4(.6f,.9f,1,1));
#endif
            }
            bool onPanel = CheckCollisionPointRec(mouse,snapshotBtn) || CheckCollisionPointRec(mouse,baitBtn) || CheckCollisionPointRec(mouse,airstrikeBtn) || CheckCollisionPointRec(mouse,reflexBtn) || CheckCollisionPointRec(mouse, endTurnBtn) || CheckCollisionPointRec(mouse, moveBtn) ||
                   CheckCollisionPointRec(mouse, knifeBtn)   || CheckCollisionPointRec(mouse, pistolBtn) ||
                   CheckCollisionPointRec(mouse, shotgunBtn) || CheckCollisionPointRec(mouse, grenadeBtn) ||
                   CheckCollisionPointRec(mouse, molotovBtn) || CheckCollisionPointRec(mouse, mineBtn) ||
                   CheckCollisionPointRec(mouse, icePickBtn) || CheckCollisionPointRec(mouse, guideBtn) ||
                   CheckCollisionPointRec(mouse, returnHubTopBtn) || CheckCollisionPointRec(mouse, warpBoltBtn);

            // ══════════════════════════════════════════════════════════════
            // INPUT HANDLING — mirrors main.cpp's event loop for Playing scene
            // ══════════════════════════════════════════════════════════════

            if (state.current_scene == GameScene::Playing &&
                !state.game_over && !state.game_won &&
                !showGuide && !showConfirmReturnHub && !showConfirmExitGame &&
                mouseClicked) {
                if (CheckCollisionPointRec(mouse,reflexBtn)) { state.reflex_enabled=!state.reflex_enabled; } else if (CheckCollisionPointRec(mouse, guideBtn)) {
                    showGuide = true;
                    guideScroll = 0.0f;
    #ifndef __EMSCRIPTEN__
                    // Reload from disk so edits to guide.txt are reflected immediately
                    guideSections = loadGuide(resolveGuidePath(),state.use_vietnamese);
    #else
                    guideSections = loadGuide("",state.use_vietnamese);
    #endif
                } else if (CheckCollisionPointRec(mouse, returnHubTopBtn)) {
                    showConfirmReturnHub = true;
                }
            }

            if (state.current_scene == GameScene::Playing &&
                !state.game_over && !state.game_won &&
                state.phase == TurnPhase::HumanTurn &&
                !state.human.is_paralyzed &&
                !showGuide && !showConfirmReturnHub && !showConfirmExitGame &&
                mouseClicked) {

                auto affordable = [&](InputMode mode){return state.human.stamina >= state.action_cost(mode);};

                if (CheckCollisionPointRec(mouse,baitBtn) && affordable(InputMode::TargetBait) && state.human.bait>0) {state.input_mode=InputMode::TargetBait;} else if (CheckCollisionPointRec(mouse,airstrikeBtn)) {state.call_airstrike();} else if (CheckCollisionPointRec(mouse, moveBtn) && affordable(InputMode::MoveMode)) {
                    state.input_mode = InputMode::MoveMode;
                } else if (CheckCollisionPointRec(mouse, knifeBtn) && affordable(InputMode::TargetKnife)) {
                    state.input_mode = InputMode::TargetKnife;
                } else if (CheckCollisionPointRec(mouse, pistolBtn) && affordable(InputMode::TargetPistol) && state.human.pistol_ammo > 0) {
                    state.input_mode = InputMode::TargetPistol;
                } else if (CheckCollisionPointRec(mouse, shotgunBtn) && affordable(InputMode::TargetShotgun) && state.human.shotgun_ammo > 0) {
                    state.input_mode = InputMode::TargetShotgun;
                } else if (CheckCollisionPointRec(mouse, grenadeBtn) && affordable(InputMode::TargetGrenade) && state.human.grenades > 0) {
                    state.input_mode = InputMode::TargetGrenade;
                } else if (CheckCollisionPointRec(mouse, molotovBtn) && affordable(InputMode::TargetMolotov) && state.human.molotovs > 0) {
                    state.input_mode = InputMode::TargetMolotov;
                } else if (CheckCollisionPointRec(mouse, warpBoltBtn) && affordable(InputMode::TargetWarpBolt) && state.human.warp_ammo > 0) {
                    state.input_mode = InputMode::TargetWarpBolt;
                } else if (CheckCollisionPointRec(mouse, mineBtn) && affordable(InputMode::TargetMine) && state.human.mines > 0 &&
                           !state.get_valid_mine_cells(state.human.pos).empty()) {
                    // Enter mine-placement mode — player must click a valid tile
                    state.input_mode = InputMode::TargetMine;
                } else if (CheckCollisionPointRec(mouse, icePickBtn)) {
                    int cost = state.human.is_frozen
                        ? GameConstants::Weapons::ICE_PICK_STAMINA_COST_FROZEN
                        : GameConstants::Weapons::ICE_PICK_STAMINA_COST_NORMAL;
                    bool onIceNow = state.grid[state.human.pos.x][state.human.pos.y] == Terrain::Ice;
                    if (onIceNow && state.human.stamina >= cost) {
                        state.use_ice_pick();
                    }
                } else if (CheckCollisionPointRec(mouse, endTurnBtn)) {
                    state.end_turn_with_banner();
                }
            }

            // Board click — mirrors main.cpp's MouseButtonPressed handling for the board
            if (state.current_scene == GameScene::Playing &&
                !state.game_over && !state.game_won &&
                state.phase == TurnPhase::HumanTurn &&
                !state.human.is_paralyzed &&
                !showGuide && !showConfirmReturnHub && !showConfirmExitGame &&
                mouseClicked && !onPanel) {

                int lx = int(std::floor((mouse.x - boardOffset) / cellSize));
                int ly = int(std::floor((mouse.y - boardOffset) / cellSize));
                int tx = viewX + lx;
                int ty = viewY + ly;

                if (lx >= 0 && lx < VIEW_CELLS && ly >= 0 && ly < VIEW_CELLS &&
                    tx >= 0 && tx < state.width && ty >= 0 && ty < state.height) {
                    state.handle_board_click(tx,ty,cellSize,boardOffset);
                }
            }
}
