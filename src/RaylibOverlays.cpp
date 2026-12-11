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
    if (!training.active && (state.game_over || state.game_won) && endingElapsed>=2.4f) {
        if (!endMusicPlayed) {
            if(state.music_enabled) AudioManager::getInstance().playMusic(state.game_won ? "victory" : "defeat");
            endMusicPlayed = true;
        }

        // Count kills this wave (zombies with hp <= 0)
        if (!waveKillsCounted) {
            waveKills = 0;
            for (const auto& z : state.zombies) if (z->hp <= 0) waveKills++;
            waveKillsCounted = true;
        }

        if(!survivalMode || state.game_over)saveRecord(survivalMode);
        // ── SURVIVAL WIN: "Next Wave" popup ─────────────────────────
        if (survivalMode && state.game_won) {
            Rectangle popup = { 1400/2.0f - 440, 654/2.0f - 140, 880, 280 };
            DrawRectangle(0, 0, 1400, 654, Color{0, 0, 0, 160});
            DrawRectangleRec(popup, Color{25,31,27,255});
            DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});

            DrawText("WAVE CLEARED!", (int)popup.x + 20, (int)popup.y + 20, 24,
                     Color{60, 240, 80, 255});
            DrawText(TextFormat("Wave: %d   Kills this wave: %d   Total kills: %d",
                     survivalWave + 1, waveKills, survivalKills + waveKills),
                     (int)popup.x + 20, (int)popup.y + 58, 18, RAYWHITE);
            DrawText(TextFormat("HP: %d   Pistol: %d   Shotgun: %d   Grenades: %d   Mines: %d   Molotovs: %d",
                     state.human.hp, state.human.pistol_ammo, state.human.shotgun_ammo,
                     state.human.grenades, state.human.mines, state.human.molotovs),
                     (int)popup.x + 20, (int)popup.y + 84, 17, Color{200, 220, 200, 255});
            DrawText("Journal: Another page, another fight.",popup.x+20,popup.y+155,17,RAYWHITE);
            DrawText("Your HP and ammo carry over to the next wave.",
                     (int)popup.x + 20, (int)popup.y + 122, 17, Color{160, 160, 160, 255});

            Rectangle nextBtn   = { popup.x + 30,  popup.y + 200, 210, 42 };
            Rectangle hubBtn    = { popup.x + 640, popup.y + 200, 210, 42 };
            DrawRectangleRec(nextBtn, Color{34,42,34,255}); DrawRectangleLinesEx(nextBtn,1,Color{67,78,59,255});
            drawCenteredText("Next Wave!", nextBtn, 18, WHITE);
            DrawRectangleRec(hubBtn, Color{34,42,34,255}); DrawRectangleLinesEx(hubBtn,1,Color{67,78,59,255});
            drawCenteredText("Retreat to HUB", hubBtn, 18, WHITE);

            if (mouseClicked && CheckCollisionPointRec(mouse, nextBtn)) {
                // Save carry-over stats
                int carry_hp       = state.human.hp;
                int carry_pistol   = state.human.pistol_ammo;
                int carry_shotgun  = state.human.shotgun_ammo;
                int carry_grenades = state.human.grenades;
                int carry_mines    = state.human.mines;
                int carry_molotovs = state.human.molotovs;
                int carry_warp     = state.human.warp_ammo;
                int carry_bait = state.human.bait;

                runTurns+=state.current_turn;runAir+=state.airstrike_calls;runMulti=std::max(runMulti,state.record_multi);runDamage+=state.record_damage;runLoot.append(state.record_loot);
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
                state.human.bait = carry_bait;

                centerViewOnHuman();
                AudioManager::getInstance().playMusic("battle");
                endMusicPlayed = false; endingElapsed=0.f;
            }
            if (mouseClicked && CheckCollisionPointRec(mouse, hubBtn)) {
                saveRecord(true);
                survivalKills += waveKills;
                waveKills = 0; waveKillsCounted = false;
                survivalWave = 0; survivalKills = 0;
                state.current_scene = GameScene::MainMenu;
                AudioManager::getInstance().playMusic("menu");
                endMusicPlayed = false; endingElapsed=0.f;
            }

        // ── SURVIVAL DEFEAT: summary popup ──────────────────────────
        } else if (survivalMode && state.game_over) {
            Rectangle popup = { 1400/2.0f - 300, 654/2.0f - 140, 600, 280 };
            DrawRectangle(0, 0, 1400, 654, Color{0, 0, 0, 170});
            DrawRectangleRec(popup, Color{25,31,27,255});
            DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});

            DrawText("SURVIVAL ENDED", (int)popup.x + 20, (int)popup.y + 20, 24,
                     Color{240, 60, 60, 255});
            DrawText("─── YOUR RUN ───",
                     (int)popup.x + 20, (int)popup.y + 58, 18, Color{180, 180, 180, 255});
            DrawText(TextFormat("Waves cleared:    %d", survivalWave),
                     (int)popup.x + 40, (int)popup.y + 86, 19, RAYWHITE);
            DrawText(TextFormat("Total kills:      %d", survivalKills + waveKills),
                     (int)popup.x + 40, (int)popup.y + 112, 19, RAYWHITE);
            DrawText(TextFormat("Fell on wave:     %d", survivalWave + 1),
                     (int)popup.x + 40, (int)popup.y + 138, 19, Color{220, 160, 60, 255});
            // Simple rank
            const char* rank =
                survivalWave >= 10 ? "RANK: LEGENDARY" :
                survivalWave >= 7  ? "RANK: VETERAN"   :
                survivalWave >= 4  ? "RANK: SOLDIER"   :
                survivalWave >= 2  ? "RANK: RECRUIT"   : "RANK: FRESH MEAT";
            DrawText(rank, (int)popup.x + 40, (int)popup.y + 170, 20,
                     Color{255, 210, 60, 255});

            DrawText(newRecord?"NEW PERSONAL RECORD!":newMedals?"ACHIEVEMENT UNLOCKED!":"Journal recovered. The writer never returned.",popup.x+20,popup.y+193,16,RAYWHITE);
            Rectangle retryBtn = { popup.x + 30,  popup.y + 220, 200, 42 };
            Rectangle hubBtn2  = { popup.x + 370, popup.y + 220, 200, 42 };
            DrawRectangleRec(retryBtn, Color{34,42,34,255}); DrawRectangleLinesEx(retryBtn,1,Color{67,78,59,255});
            drawCenteredText("Try Again", retryBtn, 18, WHITE);
            DrawRectangleRec(hubBtn2, Color{34,42,34,255}); DrawRectangleLinesEx(hubBtn2,1,Color{67,78,59,255});
            drawCenteredText("Return to HUB", hubBtn2, 18, WHITE);

            if (mouseClicked && CheckCollisionPointRec(mouse, retryBtn)) {
                // Retry from wave 1 with fresh stats
                beginRecord(recordMode==9);
                survivalWave = 0; survivalKills = 0;
                waveKills = 0; waveKillsCounted = false;
                summaryTurn=0;showHistory=false;state.init_game();
                centerViewOnHuman();
                AudioManager::getInstance().playMusic("battle");
                endMusicPlayed = false; endingElapsed=0.f;
            }
            if (mouseClicked && CheckCollisionPointRec(mouse, hubBtn2)) {
                survivalWave = 0; survivalKills = 0;
                waveKills = 0; waveKillsCounted = false;
                state.current_scene = GameScene::MainMenu;
                AudioManager::getInstance().playMusic("menu");
                endMusicPlayed = false; endingElapsed=0.f;
            }

        // ── NORMAL MODE popup (unchanged behaviour) ──────────────────
        } else {
            Rectangle popup = { 1400/2.0f - 330, 654/2.0f - 150, 660, 300 };
            DrawRectangle(0, 0, 1400, 654, Color{0, 0, 0, 150});
            DrawRectangleRec(popup, Color{25,31,27,255});
            DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});

            const char* msg = state.game_over ? (state.human.hp<=0?"OPERATION FAILED! YOU DIED.":"OPERATION FAILED! TIME EXPIRED.")
                                               : "MISSION ACCOMPLISHED! SECTOR CLEAN.";
            DrawText(msg, (int)popup.x + 20, (int)popup.y + 30, 20, RAYWHITE);

            DrawText(TextFormat("Score: %d",state.achievement_score()),popup.x+20,popup.y+65,20,GOLD);
            DrawText(state.game_won?"Journal: I lived to write another page.":state.human.hp<=0?"Journal recovered. The writer never returned.":"Journal: I ran out of time.",popup.x+20,popup.y+102,19,RAYWHITE);
            DrawText(TextFormat("Turns: %d / %d    Eliminated: %d / %d",state.current_turn,state.active_config.turn_limit,waveKills,int(state.zombies.size())),popup.x+20,popup.y+140,19,RAYWHITE);
            DrawText(TextFormat("HP: %d    Airstrikes: %d",state.human.hp,state.airstrike_calls),popup.x+20,popup.y+172,19,RAYWHITE);
            if(newRecord||newMedals)DrawText(newRecord?"NEW PERSONAL RECORD!":"ACHIEVEMENT UNLOCKED!",popup.x+20,popup.y+205,19,GOLD);
            Rectangle returnBtn = { popup.x + 230, popup.y + 240, 200, 40 };
            DrawRectangleRec(returnBtn, Color{34,42,34,255}); DrawRectangleLinesEx(returnBtn,1,Color{67,78,59,255});
            drawCenteredText("Return to HUB", returnBtn, 18, WHITE);
            if (mouseClicked && CheckCollisionPointRec(mouse, returnBtn)) {
                waveKills = 0; waveKillsCounted = false;
                state.current_scene = GameScene::MainMenu;
                AudioManager::getInstance().playMusic("menu");
                endMusicPlayed = false; endingElapsed=0.f;
            }
        }
    }

    // ── Game Guide popup (collapsible sections + scrollable) ──
    if (showGuide) {
        const float POPUP_W = 1240.0f, POPUP_H = 620.0f;
        Rectangle gpopup = { 1400/2.0f - POPUP_W/2, 654/2.0f - POPUP_H/2, POPUP_W, POPUP_H };
        DrawRectangle(0, 0, 1400, 654, Color{0, 0, 0, 160});
        DrawRectangleRec(gpopup, Color{25,31,27,255});
        DrawRectangleLinesEx(gpopup, 2, Color{67,78,59,255});
        DrawRectangle(int(gpopup.x),int(gpopup.y),int(gpopup.width),3,Color{158,174,113,255});
        DrawText("ZOMCHESS — GAME GUIDE", gpopup.x+20, gpopup.y+12, 26, Color{240,230,90,255});

        constexpr float SCROLL_BAR_W=12, SECTION_H=38, SECTION_GAP=6;
        Rectangle guideBox={gpopup.x+16,gpopup.y+52,gpopup.width-48,gpopup.height-108};
        DrawRectangleRec(guideBox,Color{15,15,18,255});
        const float textWidth=guideBox.width-64;
        // The manuals are already localized. Measure and draw the same UTF-8 text.
        auto wrap=[&](const std::string& text,float size){
            std::vector<std::string> lines;
            std::istringstream input(text);
            std::string word,line;
            auto fits=[&](const std::string& value){return MeasureTextEx(gameFont,value.c_str(),size,1).x<=textWidth;};
            while(input>>word){
                std::string candidate=line.empty()?word:line+" "+word;
                if(fits(candidate)){line=std::move(candidate);continue;}
                if(!line.empty()){lines.push_back(std::move(line));line.clear();}
                // Split exceptionally long tokens only at UTF-8 codepoint boundaries.
                for(size_t pos=0;pos<word.size();){
                    size_t end=pos+1;
                    while(end<word.size() && (static_cast<unsigned char>(word[end])&0xc0)==0x80)++end;
                    auto next=line+word.substr(pos,end-pos);
                    if(!line.empty()&&!fits(next)){lines.push_back(std::move(line));line.clear();}
                    line+=word.substr(pos,end-pos);pos=end;
                }
            }
            if(!line.empty())lines.push_back(std::move(line));
            return lines;
        };
        struct GuideRow {std::vector<std::string> lines;float size,step,height;};
        std::vector<std::vector<GuideRow>> rows;
        for(const auto& sec:guideSections){
            auto& group=rows.emplace_back();
            for(const auto& e:sec.entries){
                float size=e.level==1?22.f:20.f;
                auto lines=wrap(e.text,size);
                float step=size+6, height=step*lines.size()+8;
                group.push_back({std::move(lines),size,step,height});
            }
        }
        auto measureContent=[&](){
            float h=12;
            for(size_t i=0;i<guideSections.size();++i){
                h+=SECTION_H+SECTION_GAP;
                if(guideSections[i].expanded)for(const auto& r:rows[i])h+=r.height;
            }
            return h;
        };
        float contentH=measureContent(),maxScroll=std::max(0.f,contentH-guideBox.height);
        bool inGuide=CheckCollisionPointRec(mouse,guideBox);
        if(inGuide)guideScroll-=GetMouseWheelMove()*72.f;
        guideScroll=std::clamp(guideScroll,0.f,maxScroll);
        // Handle section clicks before rendering, so layout and scrollbar agree.
        if(mouseClicked&&inGuide){
            float y=guideBox.y+6-guideScroll;
            for(size_t i=0;i<guideSections.size();++i){
                auto& sec=guideSections[i];
                if(CheckCollisionPointRec(mouse,{guideBox.x+4,y,guideBox.width-8,SECTION_H-2})){
                    sec.expanded=!sec.expanded;break;
                }
                y+=SECTION_H+SECTION_GAP;
                if(sec.expanded)for(const auto& r:rows[i])y+=r.height;
            }
        }
        contentH=measureContent();maxScroll=std::max(0.f,contentH-guideBox.height);
        guideScroll=std::clamp(guideScroll,0.f,maxScroll);
        Rectangle track={guideBox.x+guideBox.width+4,guideBox.y,SCROLL_BAR_W,guideBox.height};
        if(maxScroll>0){
            float barH=std::max(28.f,track.height*guideBox.height/contentH);
            if(IsMouseButtonDown(MOUSE_BUTTON_LEFT)&&CheckCollisionPointRec(mouse,track))
                guideScroll=std::clamp((mouse.y-track.y-barH/2)/(track.height-barH),0.f,1.f)*maxScroll;
            DrawRectangleRec(track,Color{30,30,30,255});
            DrawRectangleRec({track.x,track.y+guideScroll/maxScroll*(track.height-barH),track.width,barH},Color{158,174,113,255});
        }
        BeginScissorMode(int(guideBox.x),int(guideBox.y),int(guideBox.width),int(guideBox.height));
        float cy=guideBox.y+6-guideScroll;
        auto visible=[&](float h){return cy+h>guideBox.y&&cy<guideBox.y+guideBox.height;};
        for(size_t i=0;i<guideSections.size();++i){
            const auto& sec=guideSections[i];
            Rectangle hdr={guideBox.x+4,cy,guideBox.width-8,SECTION_H-2};
            if(visible(SECTION_H)){
                DrawRectangleRec(hdr,inGuide&&CheckCollisionPointRec(mouse,hdr)?Color{55,70,55,255}:Color{38,50,38,255});
                DrawRectangleLinesEx(hdr,1,Color{80,130,80,180});
                DrawTextEx(gameFont,sec.expanded?"v":">",{hdr.x+10,cy+7},22,1,Color{130,220,130,255});
                DrawTextEx(gameFont,sec.title.c_str(),{hdr.x+36,cy+7},22,1,Color{200,240,180,255});
            }
            cy+=SECTION_H;
            if(sec.expanded)for(size_t k=0;k<rows[i].size();++k){
                const auto& r=rows[i][k];const auto& entry=sec.entries[k];
                if(visible(r.height)){
                    bool heading=entry.level==1;
                    if(!heading){
                        using art::Sprite;
                        constexpr std::pair<std::string_view,Sprite> examples[]={
                            {"Junk:",Sprite::Junk},{"HealthPotion:",Sprite::Health},{"StaminaPotion:",Sprite::Stamina},
                            {"PistolAmmo:",Sprite::PistolAmmo},{"ShotgunAmmo:",Sprite::ShotgunAmmo},{"WarpBolt:",Sprite::Warp},
                            {"Grenade:",Sprite::Grenade},{"Molotov:",Sprite::Molotov},{"Mine:",Sprite::Mine},
                            {"Đạn lục:",Sprite::PistolAmmo},{"Đạn săn:",Sprite::ShotgunAmmo}};
                        Sprite icon=Sprite::Count;
                        for(const auto& [prefix,sprite]:examples)if(std::string_view(entry.text).starts_with(prefix)){icon=sprite;break;}
                        if(icon!=Sprite::Count)boardArt.draw(icon,{guideBox.x+16,cy+3,22,22});
                        else DrawCircle(int(guideBox.x+25),int(cy+12),3,Color{160,160,160,255});
                    }
                    float y=cy+3;
                    for(const auto& line:r.lines){
                        DrawTextEx(gameFont,line.c_str(),{guideBox.x+(heading?20.f:46.f),y},r.size,1,heading?Color{130,200,240,255}:RAYWHITE);
                        y+=r.step;
                    }
                }
                cy+=r.height;
            }
            cy+=SECTION_GAP;
        }
        EndScissorMode();

        // ── Close button ────────────────────────────────────────────────
        Rectangle closeBtn = { gpopup.x + gpopup.width/2 - 80, gpopup.y + gpopup.height - 46, 160, 34 };
        DrawRectangleRec(closeBtn, Color{34,42,34,255}); DrawRectangleLinesEx(closeBtn,1,Color{67,78,59,255});
        drawCenteredText("Close", closeBtn, 18, WHITE);
        if (mouseClicked && CheckCollisionPointRec(mouse, closeBtn))
            showGuide = false;
    }

    // ── Confirm: Exit Game popup ──
    if (showConfirmExitGame) {
        DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 150});
        Rectangle popup = { GetScreenWidth()/2.0f - 350, GetScreenHeight()/2.0f - 90, 700, 180 };
        DrawRectangleRec(popup, Color{25,31,27,255});
        DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});
        DrawText("WARNING: All unsaved progress will be lost!", (int)popup.x + 20, (int)popup.y + 20, 18, Color{255,200,80,255});
        DrawText("Are you sure you want to quit the game?", (int)popup.x + 20, (int)popup.y + 50, 18, RAYWHITE);

        Rectangle yesBtn = { popup.x + 40,  popup.y + 110, 180, 40 };
        Rectangle noBtn  = { popup.x + 480, popup.y + 110, 180, 40 };
        DrawRectangleRec(yesBtn, Color{34,42,34,255}); DrawRectangleLinesEx(yesBtn,1,Color{67,78,59,255});
        drawCenteredText("Yes, Quit Game", yesBtn, 18, WHITE);
        DrawRectangleRec(noBtn, Color{34,42,34,255}); DrawRectangleLinesEx(noBtn,1,Color{67,78,59,255});
        drawCenteredText("Cancel", noBtn, 18, WHITE);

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
        Rectangle popup = { GetScreenWidth()/2.0f - 350, GetScreenHeight()/2.0f - 90, 700, 180 };
        DrawRectangleRec(popup, Color{25,31,27,255});
        DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});
        DrawText("WARNING: All progress in the current match will be lost!", (int)popup.x + 20, (int)popup.y + 20, 18, Color{255,200,80,255});
        DrawText("Are you sure you want to return to the Main Menu?", (int)popup.x + 20, (int)popup.y + 50, 18, RAYWHITE);

        Rectangle yesBtn = { popup.x + 40,  popup.y + 110, 180, 40 };
        Rectangle noBtn  = { popup.x + 480, popup.y + 110, 180, 40 };
        DrawRectangleRec(yesBtn, Color{34,42,34,255}); DrawRectangleLinesEx(yesBtn,1,Color{67,78,59,255});
        drawCenteredText("Yes, Exit Match", yesBtn, 18, WHITE);
        DrawRectangleRec(noBtn, Color{34,42,34,255}); DrawRectangleLinesEx(noBtn,1,Color{67,78,59,255});
        drawCenteredText("Cancel", noBtn, 18, WHITE);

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
