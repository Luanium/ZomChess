#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <sstream>

void RaylibApp::renderPanel() {
    DrawText(TextFormat("TURN %d/%d | ST %d | HP %d | Pos [%d,%d] | Env: %s",
                         state.current_turn, state.turn_limit, state.human.stamina, state.human.hp,
                         state.human.pos.x + 1, state.human.pos.y + 1, state.last_environment_event.c_str()),
             (int)panelX, (int)boardOffset, 18, (Color){130, 220, 255, 255});

    // ── Music / SFX toggles (in-game) ──
    {
        float musicX = panelX + panelW - 190, sfxX = panelX + panelW - 80;
        float checkY = boardOffset - 4;
        bool musicClickG = drawCheckbox(mouse, mouseClicked, musicX, checkY, state.music_enabled, "Music", 13);
        bool sfxClickG   = drawCheckbox(mouse, mouseClicked, sfxX, checkY, state.sfx_enabled, "SFX", 13);

        if (musicClickG &&
            !showGuide && !showConfirmReturnHub && !showConfirmExitGame && !state.game_over && !state.game_won) {
            state.music_enabled = !state.music_enabled;
            if (state.music_enabled) AudioManager::getInstance().playMusic("battle");
            else AudioManager::getInstance().stopMusic();
        }
        if (sfxClickG &&
            !showGuide && !showConfirmReturnHub && !showConfirmExitGame && !state.game_over && !state.game_won) {
            state.sfx_enabled = !state.sfx_enabled;
            state.setSfxEnabled(state.sfx_enabled);
        }
    }

    if (state.game_over) DrawText("GAME OVER", 20, (int)(state.height * cellSize + boardOffset + 50), 24, RED);
    if (state.game_won)  DrawText("YOU WON",   20, (int)(state.height * cellSize + boardOffset + 50), 24, GREEN);

    DrawText(state.active_config.enable_environment?
        (state.forecast_weather<0?"Forecast: resolving current weather":TextFormat("Forecast: %s (%d%%)",state.forecast_name(),state.forecast_confidence())):
        "Forecast: weather disabled",panelX,boardOffset+19,13,Color{155,210,231,255});
    DrawLine((int)panelX, (int)(boardOffset + 32), (int)(panelX + panelW), (int)(boardOffset + 32), (Color){70,70,70,255});

    // ── Top row: End Turn / Game Guide / Return Hub ──
    bool humanTurnUI = (state.phase == TurnPhase::HumanTurn && !state.game_over && !state.game_won);
    DrawRectangleRec(endTurnBtn, humanTurnUI ? DARKGREEN : GRAY);
    drawCenteredText("END TURN", endTurnBtn, 18, WHITE);

    DrawRectangleRec(guideBtn, (Color){160, 130, 10, 255});
    drawCenteredText("GUIDE", guideBtn, 18, WHITE);

    DrawRectangleRec(returnHubTopBtn, (Color){160, 20, 20, 255});
    drawCenteredText("Return Hub", returnHubTopBtn, 17, WHITE);

    DrawLine((int)panelX, (int)(boardOffset + 88), (int)(panelX + panelW), (int)(boardOffset + 88), (Color){70,70,70,255});

    // ── Actions label (own line, not overlapped by the separator) ──
    DrawText("Actions", (int)panelX, (int)(boardOffset + 92), 16, (Color){255, 140, 220, 255});

    // Unified weapon-button coloring: bright base, orange when active (selected),
    // dim/dark when unusable (disabled), so the player instantly reads availability.
    auto weaponBtnColor = [&](bool isActive, bool isDisabled) -> Color {
        if (isActive) return (Color){230, 140, 20, 255};       // orange = selected
        if (isDisabled) return (Color){45, 45, 48, 255};        // dark = unusable
        return (Color){70, 90, 100, 255};                       // bright neutral = usable
    };

    bool humanTurnNow = (state.phase == TurnPhase::HumanTurn && !state.game_over && !state.game_won && !state.human.is_paralyzed);
    int icePickCost = state.human.is_frozen
        ? GameConstants::Weapons::ICE_PICK_STAMINA_COST_FROZEN
        : GameConstants::Weapons::ICE_PICK_STAMINA_COST_NORMAL;
    bool onIceUI = state.grid[state.human.pos.x][state.human.pos.y] == Terrain::Ice;
    bool noAdjZombie = true;
    for (const auto& z : state.zombies) {
        if (z->hp > 0 && std::abs(z->pos.x - state.human.pos.x) <= 1 && std::abs(z->pos.y - state.human.pos.y) <= 1) { noAdjZombie = false; break; }
    }
    auto insufficient = [&](InputMode mode){return state.human.stamina < state.action_cost(mode);};

    bool moveDisabled    = !humanTurnNow || insufficient(InputMode::MoveMode);
    bool knifeDisabled   = !humanTurnNow || insufficient(InputMode::TargetKnife) || noAdjZombie;
    bool icePickDisabled = !humanTurnNow || !onIceUI || state.human.stamina < icePickCost;
    bool pistolDisabled  = !humanTurnNow || insufficient(InputMode::TargetPistol) || state.human.pistol_ammo <= 0;
    bool shotgunDisabled = !humanTurnNow || insufficient(InputMode::TargetShotgun) || state.human.shotgun_ammo <= 0;
    bool warpBoltDisabled = !humanTurnNow || insufficient(InputMode::TargetWarpBolt) || state.human.warp_ammo <= 0;
    bool grenadeDisabled = !humanTurnNow || insufficient(InputMode::TargetGrenade) || state.human.grenades <= 0;
    bool molotovDisabled = !humanTurnNow || insufficient(InputMode::TargetMolotov) || state.human.molotovs <= 0;
    bool mineDisabled    = !humanTurnNow || insufficient(InputMode::TargetMine) || state.human.mines <= 0 ||
                            state.get_valid_mine_cells(state.human.pos).empty();

    DrawRectangleRec(moveBtn, weaponBtnColor(state.input_mode == InputMode::MoveMode, moveDisabled));
    drawCenteredText("Move", moveBtn, 17, WHITE);
    boardArt.draw(art::Sprite::Move,{moveBtn.x+6,moveBtn.y+4,28,28});

    DrawRectangleRec(knifeBtn, weaponBtnColor(state.input_mode == InputMode::TargetKnife, knifeDisabled));
    drawCenteredText("Knife", knifeBtn, 17, WHITE);
    boardArt.draw(art::Sprite::Knife,{knifeBtn.x+6,knifeBtn.y+4,28,28});

    DrawRectangleRec(icePickBtn, weaponBtnColor(false, icePickDisabled));
    drawCenteredText(TextFormat("Ice Pick [-%d ST]", icePickCost), icePickBtn, 16, WHITE);
    boardArt.draw(art::Sprite::IcePick,{icePickBtn.x+6,icePickBtn.y+4,28,28});

    DrawRectangleRec(pistolBtn, weaponBtnColor(state.input_mode == InputMode::TargetPistol, pistolDisabled));
    drawCenteredText(TextFormat("Pistol (%d)", state.human.pistol_ammo), pistolBtn, 17, WHITE);
    boardArt.draw(art::Sprite::Pistol,{pistolBtn.x+6,pistolBtn.y+4,28,28});

    DrawRectangleRec(shotgunBtn, weaponBtnColor(state.input_mode == InputMode::TargetShotgun, shotgunDisabled));
    drawCenteredText(TextFormat("Shotgun (%d)", state.human.shotgun_ammo), shotgunBtn, 17, WHITE);
    boardArt.draw(art::Sprite::Shotgun,{shotgunBtn.x+6,shotgunBtn.y+4,28,28});

    DrawRectangleRec(warpBoltBtn, weaponBtnColor(state.input_mode == InputMode::TargetWarpBolt, warpBoltDisabled));
    drawCenteredText(TextFormat("Warp Bolt (%d)", state.human.warp_ammo), warpBoltBtn, 15, WHITE);
    boardArt.draw(art::Sprite::Warp,{warpBoltBtn.x+6,warpBoltBtn.y+4,28,28});

    DrawRectangleRec(grenadeBtn, weaponBtnColor(state.input_mode == InputMode::TargetGrenade, grenadeDisabled));
    drawCenteredText(TextFormat("Grenade (%d)", state.human.grenades), grenadeBtn, 16, WHITE);
    boardArt.draw(art::Sprite::Grenade,{grenadeBtn.x+6,grenadeBtn.y+4,28,28});

    DrawRectangleRec(molotovBtn, weaponBtnColor(state.input_mode == InputMode::TargetMolotov, molotovDisabled));
    drawCenteredText(TextFormat("Molotov (%d)", state.human.molotovs), molotovBtn, 16, WHITE);
    boardArt.draw(art::Sprite::Molotov,{molotovBtn.x+6,molotovBtn.y+4,28,28});

    DrawRectangleRec(mineBtn, weaponBtnColor(state.input_mode == InputMode::TargetMine, mineDisabled));
    drawCenteredText(TextFormat("Mine (%d)", state.human.mines), mineBtn, 17, WHITE);
    boardArt.draw(art::Sprite::Mine,{mineBtn.x+6,mineBtn.y+4,28,28});

    DrawLine((int)panelX, (int)(boardOffset + 255), (int)(panelX + panelW), (int)(boardOffset + 255), (Color){70,70,70,255});

    // ── Two-column section: Zombies (left) | Terrain + Status (right) ──
    float sectionY = boardOffset + 265;
    float colLeftW = panelW * 0.55f; // wide enough for 10 zombies per row
    float colRightX = panelX + colLeftW + 20.0f;
    float colRightW = panelW - colLeftW - 20.0f;

    // Left column: zombie type legend with live counts (replaces the scrollable #index list)
    int aliveCount = 0;
    for (const auto& z : state.zombies) if (z->hp > 0) aliveCount++;
    DrawText(TextFormat("Zombies: %d", aliveCount), (int)panelX, (int)sectionY, 16, (Color){255,100,100,255});

    {
        int cvClever = 0, cvFast = 0, cvExploding = 0, cvVampire = 0, cvSick = 0, cvCorruptor = 0;
        for (const auto& z : state.zombies) {
            if (z->hp <= 0) continue;
            switch (z->type) {
                case ZombieType::Clever:    cvClever++; break;
                case ZombieType::Fast:      cvFast++; break;
                case ZombieType::Exploding: cvExploding++; break;
                case ZombieType::Vampire:   cvVampire++; break;
                case ZombieType::Sick:      cvSick++; break;
                case ZombieType::Corruptor: cvCorruptor++; break;
            }
        }
        struct LegendRow { const char* label; Color color; int count; };
        LegendRow rows[6] = {
            { "Clever",    zombieColor(ZombieType::Clever),    cvClever },
            { "Fast",      zombieColor(ZombieType::Fast),      cvFast },
            { "Exploder",  zombieColor(ZombieType::Exploding), cvExploding },
            { "Vampire",   zombieColor(ZombieType::Vampire),   cvVampire },
            { "Sick",      zombieColor(ZombieType::Sick),      cvSick },
            { "Corruptor", zombieColor(ZombieType::Corruptor), cvCorruptor },
        };
        float itemW = colLeftW / 3.0f;
        float ly = sectionY + 25;
        for (int i = 0; i < 6; ++i) {
            float lx = panelX + (i % 3) * itemW;
            float ry = ly + (i / 3) * 22.0f;
            boardArt.draw(art::zombie(static_cast<ZombieType>(i)),{lx-1,ry-3,20,20});
            DrawText(TextFormat("%s: %d", rows[i].label, rows[i].count), (int)lx + 20, (int)(ry - 2), 14, RAYWHITE);
        }
    }

    // Right column: Terrain + Status legend, 3-per-row grid (matches original layout)
    DrawText("Terrain", (int)colRightX, (int)sectionY, 16, (Color){230, 210, 100, 255});
    {
        float tX = colRightX;
        float tY = sectionY + 24;
        float itemW = colRightW / 3.0f;
        auto drawTerrainItem = [&](const char* label, Terrain t) {
            boardArt.tile(t,{tX,tY,15,15},0,0,0);
            DrawText(label, (int)tX + 20, (int)(tY - 2), 14, RAYWHITE);
            tX += itemW;
        };
        drawTerrainItem("Dirt", Terrain::Dirt);
        drawTerrainItem("Wall", Terrain::Wall);
        drawTerrainItem("Water", Terrain::Water);
        tX = colRightX; tY += 24;
        drawTerrainItem("Forest", Terrain::Forest);
        drawTerrainItem("Ice", Terrain::Ice);
        drawTerrainItem("Fire", Terrain::Fire);
    }
    DrawText("Status", (int)colRightX, (int)(sectionY + 62), 16, (Color){230, 210, 100, 255});
    {
        float itemW = colRightW / 3.0f;
        DrawText("B=Burned", (int)colRightX, (int)(sectionY + 84), 14, (Color){255,60,60,255});
        DrawText("F=Frozen", (int)(colRightX + itemW), (int)(sectionY + 84), 14, (Color){160,210,255,255});
        DrawText("P=Paralyzed", (int)(colRightX + itemW * 2.0f), (int)(sectionY + 84), 14, (Color){240,220,60,255});
    }

    float belowColumnsY = sectionY + 105; // matches zlistBox bottom (95) plus margin
    DrawLine((int)panelX, (int)belowColumnsY, (int)(panelX + panelW), (int)belowColumnsY, (Color){70,70,70,255});

    // ── Combat log panel — fills remaining space exactly to window bottom ──
    {
        Rectangle logBox = { panelX, belowColumnsY + 10,
                              panelW, (boardOffset + VIEW_CELLS * cellSize) - (belowColumnsY + 10) };
        DrawRectangleRec(logBox, (Color){15,15,15,230});

        static float logScroll = 0.0f;
        float lineH = 18.0f;
        float contentH = state.logs.size() * lineH;
        float maxScroll = contentH - logBox.height;
        if (maxScroll < 0) maxScroll = 0;

        if (CheckCollisionPointRec(mouse, logBox)) {
            logScroll -= GetMouseWheelMove() * 20.0f;
        }
        static float prevContentH = 0.0f;
        if (contentH > prevContentH && logScroll >= prevContentH - logBox.height - 5.0f) {
            logScroll = maxScroll;
        }
        prevContentH = contentH;

        if (logScroll < 0) logScroll = 0;
        if (logScroll > maxScroll) logScroll = maxScroll;

        BeginScissorMode((int)logBox.x, (int)logBox.y, (int)logBox.width, (int)logBox.height);
        float ly = logBox.y + 5 - logScroll;
        for (size_t i = 0; i < state.logs.size(); ++i) {
            Color c = (Color){
                (unsigned char)(state.logs[i].color.x * 255),
                (unsigned char)(state.logs[i].color.y * 255),
                (unsigned char)(state.logs[i].color.z * 255),
                255
            };
            DrawText(state.logs[i].text.c_str(), (int)logBox.x + 5, (int)ly, 13, c);
            ly += lineH;
        }
        EndScissorMode();

        if (maxScroll > 0) {
            float barH = logBox.height * (logBox.height / contentH);
            float barY = logBox.y + (logScroll / maxScroll) * (logBox.height - barH);
            DrawRectangle((int)(logBox.x + logBox.width - 6), (int)barY, 5, (int)barH, LIGHTGRAY);
        }
    }
}
