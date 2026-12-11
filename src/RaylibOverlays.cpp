#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <sstream>

void RaylibApp::renderOverlays() {
    // ── End Game popup modal — drawn last so it overlays everything ──
    if (!training.active && (state.game_over || state.game_won)) {
        if (!endMusicPlayed) {
            AudioManager::getInstance().playMusic(state.game_won ? "victory" : "defeat");
            endMusicPlayed = true;
        }

        // Count kills this wave (zombies with hp <= 0)
        if (!waveKillsCounted) {
            waveKills = 0;
            for (const auto& z : state.zombies) if (z->hp <= 0) waveKills++;
            waveKillsCounted = true;
        }

        // ── SURVIVAL WIN: "Next Wave" popup ─────────────────────────
        if (survivalMode && state.game_won) {
            Rectangle popup = { 1400/2.0f - 330, 654/2.0f - 120, 660, 240 };
            DrawRectangle(0, 0, 1400, 654, Color{0, 0, 0, 160});
            DrawRectangleRec(popup, Color{25,31,27,255});
            DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});

            DrawText("WAVE CLEARED!", (int)popup.x + 20, (int)popup.y + 20, 22,
                     Color{60, 240, 80, 255});
            DrawText(TextFormat("Wave: %d   Kills this wave: %d   Total kills: %d",
                     survivalWave + 1, waveKills, survivalKills + waveKills),
                     (int)popup.x + 20, (int)popup.y + 58, 16, RAYWHITE);
            DrawText(TextFormat("HP: %d   Pistol: %d   Shotgun: %d   Grenades: %d   Mines: %d   Molotovs: %d",
                     state.human.hp, state.human.pistol_ammo, state.human.shotgun_ammo,
                     state.human.grenades, state.human.mines, state.human.molotovs),
                     (int)popup.x + 20, (int)popup.y + 84, 14, Color{200, 220, 200, 255});
            DrawText("Your HP and ammo carry over to the next wave.",
                     (int)popup.x + 20, (int)popup.y + 112, 14, Color{160, 160, 160, 255});

            Rectangle nextBtn   = { popup.x + 30,  popup.y + 160, 210, 42 };
            Rectangle hubBtn    = { popup.x + 420, popup.y + 160, 210, 42 };
            DrawRectangleRec(nextBtn, Color{34,42,34,255}); DrawRectangleLinesEx(nextBtn,1,Color{67,78,59,255});
            drawCenteredText("Next Wave!", nextBtn, 17, WHITE);
            DrawRectangleRec(hubBtn, Color{34,42,34,255}); DrawRectangleLinesEx(hubBtn,1,Color{67,78,59,255});
            drawCenteredText("Retreat to HUB", hubBtn, 15, WHITE);

            if (mouseClicked && CheckCollisionPointRec(mouse, nextBtn)) {
                // Save carry-over stats
                int carry_hp       = state.human.hp;
                int carry_pistol   = state.human.pistol_ammo;
                int carry_shotgun  = state.human.shotgun_ammo;
                int carry_grenades = state.human.grenades;
                int carry_mines    = state.human.mines;
                int carry_molotovs = state.human.molotovs;
                int carry_warp     = state.human.warp_ammo;

                survivalWave++;
                survivalKills += waveKills;
                waveKills = 0; waveKillsCounted = false;

                // Re-init the game world (new map, new zombies)
                summaryTurn=0;showHistory=false;state.init_game();

                // Restore human carry-over stats (override what init_game set)
                state.human.hp           = carry_hp;
                state.human.pistol_ammo  = carry_pistol;
                state.human.shotgun_ammo = carry_shotgun;
                state.human.grenades     = carry_grenades;
                state.human.mines        = carry_mines;
                state.human.molotovs     = carry_molotovs;
                state.human.warp_ammo    = carry_warp;

                centerViewOnHuman();
                AudioManager::getInstance().playMusic("battle");
                endMusicPlayed = false;
            }
            if (mouseClicked && CheckCollisionPointRec(mouse, hubBtn)) {
                survivalKills += waveKills;
                waveKills = 0; waveKillsCounted = false;
                survivalWave = 0; survivalKills = 0;
                state.current_scene = GameScene::MainMenu;
                AudioManager::getInstance().playMusic("menu");
                endMusicPlayed = false;
            }

        // ── SURVIVAL DEFEAT: summary popup ──────────────────────────
        } else if (survivalMode && state.game_over) {
            Rectangle popup = { 1400/2.0f - 300, 654/2.0f - 140, 600, 280 };
            DrawRectangle(0, 0, 1400, 654, Color{0, 0, 0, 170});
            DrawRectangleRec(popup, Color{25,31,27,255});
            DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});

            DrawText("SURVIVAL ENDED", (int)popup.x + 20, (int)popup.y + 20, 22,
                     Color{240, 60, 60, 255});
            DrawText("─── YOUR RUN ───",
                     (int)popup.x + 20, (int)popup.y + 58, 16, Color{180, 180, 180, 255});
            DrawText(TextFormat("Waves cleared:    %d", survivalWave),
                     (int)popup.x + 40, (int)popup.y + 86, 17, RAYWHITE);
            DrawText(TextFormat("Total kills:      %d", survivalKills + waveKills),
                     (int)popup.x + 40, (int)popup.y + 112, 17, RAYWHITE);
            DrawText(TextFormat("Fell on wave:     %d", survivalWave + 1),
                     (int)popup.x + 40, (int)popup.y + 138, 17, Color{220, 160, 60, 255});
            // Simple rank
            const char* rank =
                survivalWave >= 10 ? "RANK: LEGENDARY" :
                survivalWave >= 7  ? "RANK: VETERAN"   :
                survivalWave >= 4  ? "RANK: SOLDIER"   :
                survivalWave >= 2  ? "RANK: RECRUIT"   : "RANK: FRESH MEAT";
            DrawText(rank, (int)popup.x + 40, (int)popup.y + 170, 18,
                     Color{255, 210, 60, 255});

            Rectangle retryBtn = { popup.x + 30,  popup.y + 210, 200, 42 };
            Rectangle hubBtn2  = { popup.x + 370, popup.y + 210, 200, 42 };
            DrawRectangleRec(retryBtn, Color{34,42,34,255}); DrawRectangleLinesEx(retryBtn,1,Color{67,78,59,255});
            drawCenteredText("Try Again", retryBtn, 16, WHITE);
            DrawRectangleRec(hubBtn2, Color{34,42,34,255}); DrawRectangleLinesEx(hubBtn2,1,Color{67,78,59,255});
            drawCenteredText("Return to HUB", hubBtn2, 15, WHITE);

            if (mouseClicked && CheckCollisionPointRec(mouse, retryBtn)) {
                // Retry from wave 1 with fresh stats
                survivalWave = 0; survivalKills = 0;
                waveKills = 0; waveKillsCounted = false;
                summaryTurn=0;showHistory=false;state.init_game();
                centerViewOnHuman();
                AudioManager::getInstance().playMusic("battle");
                endMusicPlayed = false;
            }
            if (mouseClicked && CheckCollisionPointRec(mouse, hubBtn2)) {
                survivalWave = 0; survivalKills = 0;
                waveKills = 0; waveKillsCounted = false;
                state.current_scene = GameScene::MainMenu;
                AudioManager::getInstance().playMusic("menu");
                endMusicPlayed = false;
            }

        // ── NORMAL MODE popup (unchanged behaviour) ──────────────────
        } else {
            Rectangle popup = { 1400/2.0f - 220, 654/2.0f - 100, 440, 200 };
            DrawRectangle(0, 0, 1400, 654, Color{0, 0, 0, 150});
            DrawRectangleRec(popup, Color{25,31,27,255});
            DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});

            const char* msg = state.game_over ? "OPERATION FAILED! YOU DIED."
                                               : "MISSION ACCOMPLISHED! SECTOR CLEAN.";
            DrawText(msg, (int)popup.x + 20, (int)popup.y + 30, 18, RAYWHITE);

            DrawText(TextFormat("Score: %d",state.achievement_score()),popup.x+20,popup.y+65,20,GOLD);
            Rectangle returnBtn = { popup.x + 120, popup.y + 120, 200, 40 };
            DrawRectangleRec(returnBtn, Color{34,42,34,255}); DrawRectangleLinesEx(returnBtn,1,Color{67,78,59,255});
            drawCenteredText("Return to HUB", returnBtn, 16, WHITE);
            if (mouseClicked && CheckCollisionPointRec(mouse, returnBtn)) {
                waveKills = 0; waveKillsCounted = false;
                state.current_scene = GameScene::MainMenu;
                AudioManager::getInstance().playMusic("menu");
                endMusicPlayed = false;
            }
        }
    }

    // ── Game Guide popup (collapsible sections + scrollable) ──
    if (showGuide) {
        const float POPUP_W = 720.0f, POPUP_H = 580.0f;
        Rectangle gpopup = { 1400/2.0f - POPUP_W/2, 654/2.0f - POPUP_H/2, POPUP_W, POPUP_H };
        DrawRectangle(0, 0, 1400, 654, Color{0, 0, 0, 160});
        DrawRectangleRec(gpopup, Color{25,31,27,255});
        DrawRectangleLinesEx(gpopup, 2, Color{67,78,59,255}); DrawRectangle(int(gpopup.x),int(gpopup.y),int(gpopup.width),3,Color{158,174,113,255});
        DrawText("ZOMCHESS — GAME GUIDE", (int)gpopup.x + 20, (int)gpopup.y + 14, 22, Color{240, 230, 90, 255});

        // Scrollable content area (leaves room for title + close button)
        const float SCROLL_BAR_W = 8.0f;
        Rectangle guideBox = {
            gpopup.x + 12,
            gpopup.y + 48,
            gpopup.width - 24 - SCROLL_BAR_W - 4,
            gpopup.height - 100
        };
        DrawRectangleRec(guideBox, Color{15, 15, 18, 200});

        // ── Measure total content height ────────────────────────────────
        const float SECTION_H   = 30.0f; // clickable section header row
        const float SUBSECT_H   = 22.0f; // ## subsection header row
        const float BULLET_H    = 19.0f; // - bullet row
        const float SECTION_GAP =  6.0f; // gap below each section block

        auto measureContent = [&]() -> float {
            float h = 0;
            for (const auto& sec : guideSections) {
                h += SECTION_H;
                if (sec.expanded) {
                    for (const auto& e : sec.entries)
                        h += (e.level == 1) ? SUBSECT_H : BULLET_H;
                }
                h += SECTION_GAP;
            }
            return h;
        };
        float contentH  = measureContent();
        float maxScroll = std::max(0.0f, contentH - guideBox.height);

        // Scroll with mouse wheel when hovering the content box
        if (CheckCollisionPointRec(mouse, guideBox))
            guideScroll -= GetMouseWheelMove() * 24.0f;
        guideScroll = std::max(0.0f, std::min(guideScroll, maxScroll));

        // ── Draw content inside scissor region ──────────────────────────
        BeginScissorMode((int)guideBox.x, (int)guideBox.y,
                         (int)guideBox.width, (int)guideBox.height);

        float cy = guideBox.y + 6.0f - guideScroll;

        for (auto& sec : guideSections) {
            // ── Section header (clickable toggle) ───────────────────────
            Rectangle hdrRect = { guideBox.x + 4, cy, guideBox.width - 8, SECTION_H - 2 };

            // Highlight on hover (only process when not obscured)
            bool hdrVisible = (cy + SECTION_H > guideBox.y) && (cy < guideBox.y + guideBox.height);
            if (hdrVisible) {
                bool hovered = CheckCollisionPointRec(mouse, hdrRect);
                DrawRectangleRec(hdrRect, hovered
                    ? Color{55, 70, 55, 255}
                    : Color{38, 50, 38, 255});
                DrawRectangleLinesEx(hdrRect, 1, Color{80, 130, 80, 180});

                // Arrow indicator
                const char* arrow = sec.expanded ? "v" : ">";
                DrawText(arrow, (int)(hdrRect.x + 8), (int)(cy + 7), 15, Color{130, 220, 130, 255});
                DrawText(sec.title.c_str(), (int)(hdrRect.x + 26), (int)(cy + 7), 15, Color{200, 240, 180, 255});

                if (mouseClicked && hovered) {
                    sec.expanded = !sec.expanded;
                    // Recompute scroll cap after toggling
                    float newMax = std::max(0.0f, measureContent() - guideBox.height);
                    guideScroll = std::min(guideScroll, newMax);
                }
            }
            cy += SECTION_H;

            // ── Entries (only when expanded) ────────────────────────────
            if (sec.expanded) {
                for (const auto& entry : sec.entries) {
                    bool entryVisible = (cy + BULLET_H > guideBox.y) && (cy < guideBox.y + guideBox.height);
                    if (entryVisible) {
                        if (entry.level == 1) {
                            // Subsection header ──
                            DrawText(entry.text.c_str(),
                                     (int)(guideBox.x + 18), (int)(cy + 3),
                                     14, Color{130, 200, 240, 255});
                        } else {
                            // Bullet ──
                            // Display known loot examples in the guide, never on an unidentified drop.
                            using art::Sprite;
                            const std::string_view description=entry.text;
                            constexpr std::pair<std::string_view,Sprite> examples[]={
                                {"Junk:",Sprite::Junk},{"HealthPotion:",Sprite::Health},
                                {"StaminaPotion:",Sprite::Stamina},{"PistolAmmo:",Sprite::PistolAmmo},
                                {"ShotgunAmmo:",Sprite::ShotgunAmmo},{"WarpBolt:",Sprite::Warp},
                                {"Grenade:",Sprite::Grenade},{"Molotov:",Sprite::Molotov},{"Mine:",Sprite::Mine}};
                            Sprite icon=Sprite::Count;
                            for(const auto& [prefix,sprite]:examples)
                                if(description.starts_with(prefix)){icon=sprite;break;}
                            if(icon!=Sprite::Count)boardArt.draw(icon,{guideBox.x+16,cy,17,17});
                            else DrawText("-", (int)(guideBox.x + 20), (int)(cy + 2), 13, Color{160, 160, 160, 255});
                            DrawText(entry.text.c_str(),
                                     (int)(guideBox.x + 34), (int)(cy + 2),
                                     13, RAYWHITE);
                        }
                    }
                    cy += (entry.level == 1) ? SUBSECT_H : BULLET_H;
                }
            }

            cy += SECTION_GAP;
        }

        EndScissorMode();

        // ── Scrollbar ───────────────────────────────────────────────────
        if (maxScroll > 0) {
            float trackX  = guideBox.x + guideBox.width + 2;
            float trackH  = guideBox.height;
            float barH    = std::max(20.0f, trackH * (guideBox.height / contentH));
            float barY    = guideBox.y + (guideScroll / maxScroll) * (trackH - barH);
            DrawRectangle((int)trackX, (int)guideBox.y, (int)SCROLL_BAR_W, (int)trackH,
                          Color{30, 30, 30, 200});
            DrawRectangle((int)trackX, (int)barY, (int)SCROLL_BAR_W, (int)barH,
                          Color{140, 140, 140, 220});
        }

        // ── Close button ────────────────────────────────────────────────
        Rectangle closeBtn = { gpopup.x + gpopup.width/2 - 80, gpopup.y + gpopup.height - 46, 160, 34 };
        DrawRectangleRec(closeBtn, Color{34,42,34,255}); DrawRectangleLinesEx(closeBtn,1,Color{67,78,59,255});
        drawCenteredText("Close", closeBtn, 16, WHITE);
        if (mouseClicked && CheckCollisionPointRec(mouse, closeBtn))
            showGuide = false;
    }

    // ── Confirm: Exit Game popup ──
    if (showConfirmExitGame) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 150});
        Rectangle popup = { GetScreenWidth()/2.0f - 240, GetScreenHeight()/2.0f - 90, 480, 180 };
        DrawRectangleRec(popup, Color{25,31,27,255});
        DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});
        DrawText("WARNING: All unsaved progress will be lost!", (int)popup.x + 20, (int)popup.y + 20, 15, Color{255,200,80,255});
        DrawText("Are you sure you want to quit the game?", (int)popup.x + 20, (int)popup.y + 45, 15, RAYWHITE);

        Rectangle yesBtn = { popup.x + 40,  popup.y + 110, 180, 40 };
        Rectangle noBtn  = { popup.x + 260, popup.y + 110, 180, 40 };
        DrawRectangleRec(yesBtn, Color{34,42,34,255}); DrawRectangleLinesEx(yesBtn,1,Color{67,78,59,255});
        drawCenteredText("Yes, Quit Game", yesBtn, 16, WHITE);
        DrawRectangleRec(noBtn, Color{34,42,34,255}); DrawRectangleLinesEx(noBtn,1,Color{67,78,59,255});
        drawCenteredText("Cancel", noBtn, 16, WHITE);

        if (mouseClicked && CheckCollisionPointRec(mouse, yesBtn)) {
            shouldQuit = true;
            showConfirmExitGame = false;
        } else if (mouseClicked && CheckCollisionPointRec(mouse, noBtn)) {
            showConfirmExitGame = false;
        }
    }

    // ── Confirm: Return to Hub popup ──
    if (showConfirmReturnHub) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 150});
        Rectangle popup = { GetScreenWidth()/2.0f - 240, GetScreenHeight()/2.0f - 90, 480, 180 };
        DrawRectangleRec(popup, Color{25,31,27,255});
        DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});
        DrawText("WARNING: All progress in the current match will be lost!", (int)popup.x + 20, (int)popup.y + 20, 15, Color{255,200,80,255});
        DrawText("Are you sure you want to return to the Main Menu?", (int)popup.x + 20, (int)popup.y + 45, 15, RAYWHITE);

        Rectangle yesBtn = { popup.x + 40,  popup.y + 110, 180, 40 };
        Rectangle noBtn  = { popup.x + 260, popup.y + 110, 180, 40 };
        DrawRectangleRec(yesBtn, Color{34,42,34,255}); DrawRectangleLinesEx(yesBtn,1,Color{67,78,59,255});
        drawCenteredText("Yes, Exit Match", yesBtn, 16, WHITE);
        DrawRectangleRec(noBtn, Color{34,42,34,255}); DrawRectangleLinesEx(noBtn,1,Color{67,78,59,255});
        drawCenteredText("Cancel", noBtn, 16, WHITE);

        if (mouseClicked && CheckCollisionPointRec(mouse, yesBtn)) {
            AudioManager::getInstance().stopMusic();
            if(training.active)exitTutorial();else state.current_scene = GameScene::MainMenu;
            AudioManager::getInstance().playMusic("menu");
            showConfirmReturnHub = false;
            suppressNextClick = true;
        } else if (mouseClicked && CheckCollisionPointRec(mouse, noBtn)) {
            showConfirmReturnHub = false;
            suppressNextClick = true;
        }
    }
}
