#include "Localization.h"
#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <sstream>

void RaylibApp::mainMenu(float dtSeconds) {
    const Color ink{220,222,204,255}, muted{145,153,130,255}, olive{158,174,113,255};
    const Color amber{192,154,91,255}, rust{182,99,77,255};
    const bool modal=showRecords||showCredits||showConfirmExitGame||showImportWarnPopup
#ifndef __EMSCRIPTEN__
        ||saveBrowser.is_open||loadBrowser.is_open
#endif
        ;
    const bool hubClick=mouseClicked&&!modal;
    const bool hubDown=mouseDown&&!modal;
    tutorialBtn={42,146,294,36};
    easyBtn={42,224,294,30}; mediumBtn={42,258,294,30};
    hardBtn={42,292,294,30}; Rectangle nightmareBtn={42,326,294,30}; unfairBtn={42,360,294,30};
    bool presetApplied=false;
    exportBtn={42,436,144,36}; importBtn={192,436,144,36};
    startCustomBtn={42,480,294,36};
    creditsBtn={42,570,144,34};
    Rectangle recordsBtn={42,522,294,36};
#ifndef __EMSCRIPTEN__
    quitGameBtn={192,570,144,34};
#endif
    sliderX=390; sliderW=962;

                if (ioMessageTimer > 0.0f) {
                    ioMessageTimer -= dtSeconds;
                    if (ioMessageTimer <= 0.0f) ioMessage.clear();
                }
                if (hubClick
    #ifndef __EMSCRIPTEN__
                    && !saveBrowser.is_open && !loadBrowser.is_open
    #endif
                   ) {
                    if(!showCredits&&!showConfirmExitGame&&!showImportWarnPopup&&CheckCollisionPointRec(mouse,tutorialBtn)){
                        beginTutorial();return;
                    }
                    int chosen = -1;
                    if (CheckCollisionPointRec(mouse, easyBtn))   chosen = 0;
                    if (CheckCollisionPointRec(mouse, mediumBtn)) chosen = 1;
                    if (CheckCollisionPointRec(mouse, hardBtn))   chosen = 2;
                    if (CheckCollisionPointRec(mouse, nightmareBtn)) chosen = 3;
                    if (CheckCollisionPointRec(mouse, unfairBtn)) chosen = 4;
                    if (chosen >= 0) {
                        state.apply_quick_difficulty(chosen);
                        presetApplied=true;hasImportedConfig=false;
                        ioMessage="Preset loaded. Review settings and launch.";
                        ioMessageTimer=5.f;
                    }
    #ifndef __EMSCRIPTEN__
                    if (CheckCollisionPointRec(mouse, exportBtn)) {
                        saveBrowser.open(FileBrowser::Mode::Save, "my_custom_challenge.zom"); mouseClicked=false;
                    }
                    if (CheckCollisionPointRec(mouse, importBtn)) {
                        loadBrowser.open(FileBrowser::Mode::Open, "my_custom_challenge.zom"); mouseClicked=false;
                    }
                    if (hasImportedConfig && CheckCollisionPointRec(mouse, startCustomBtn)) {
                        beginRecord(true);summaryTurn=0;showHistory=false;state.start_imported_game();
                        centerViewOnHuman();
                        state.current_scene = GameScene::Playing;
                        AudioManager::getInstance().playMusic("battle");
                        survivalWave = 0; survivalKills = 0;
                        waveKills = 0; waveKillsCounted = false; endMusicPlayed = false;
                    }
    #else
                    // WASM: use browser download/upload instead of FileBrowser
                    if (CheckCollisionPointRec(mouse, exportBtn)) {
                        std::string content = state.export_content();
                        js_download_text("challenge.zom", content.c_str());
                        ioMessage = "Exported! Check your downloads folder.";
                        ioMessageTimer = 4.0f;
                    }
                    if (CheckCollisionPointRec(mouse, importBtn)) {
                        js_open_file_picker();
                        suppressNextClick = true; // file picker steals a mouse-up event
                        ioMessage = "Select a .zom file...";
                        ioMessageTimer = 6.0f;
                    }
                    if (hasImportedConfig && CheckCollisionPointRec(mouse, startCustomBtn)) {
                        beginRecord(true);summaryTurn=0;showHistory=false;state.start_imported_game();
                        centerViewOnHuman();
                        state.current_scene = GameScene::Playing;
                        AudioManager::getInstance().playMusic("battle");
                        survivalWave = 0; survivalKills = 0;
                        waveKills = 0; waveKillsCounted = false; endMusicPlayed = false;
                    }
    #endif
                    if(hubClick&&CheckCollisionPointRec(mouse,recordsBtn)){showRecords=true;recordsScroll=0;mouseClicked=false;}
                    if (CheckCollisionPointRec(mouse, creditsBtn)) {
                        showCredits = true;
                    }
    #ifndef __EMSCRIPTEN__
                    if (CheckCollisionPointRec(mouse, quitGameBtn)) {
                        showConfirmExitGame = true;
                    }
    #endif
                }

                BeginDrawing();
                ClearBackground(Color{17,21,19,255});
                // Low-contrast tactical grid and panel framing.
                for(int x=0;x<GetScreenWidth();x+=32) DrawLine(x,0,x,GetScreenHeight(),Color{35,42,35,100});
                for(int y=0;y<GetScreenHeight();y+=32) DrawLine(0,y,GetScreenWidth(),y,Color{35,42,35,100});
                DrawRectangle(24,22,330,610,Color{25,31,27,255});
                DrawRectangleLinesEx({24,22,330,610},1,Color{67,78,59,255});
                DrawRectangle(370,22,1006,610,Color{25,31,27,255});
                DrawRectangleLinesEx({370,22,1006,610},1,Color{67,78,59,255});
                DrawRectangle(24,22,330,3,olive); DrawRectangle(370,22,1006,3,olive);
                DrawText("ZomChess",42,39,42,ink);
                DrawText("TACTICAL SURVIVAL",44,86,14,muted);
                DrawText(GameConstants::GAME_VERSION,270,90,12,muted);
                Rectangle langBtn{240,45,96,26};
                DrawRectangleRec(langBtn,Color{34,42,34,255});
                drawCenteredText(state.use_vietnamese?"VI / EN":"EN / VI",langBtn,13,ink);
                if(hubClick&&CheckCollisionPointRec(mouse,langBtn)){state.use_vietnamese=!state.use_vietnamese;localization::saveLanguage(state.use_vietnamese);}
                auto hubButton=[&](Rectangle r,const char* label,Color accent,bool enabled=true,bool primary=false){
                    bool hover=enabled&&!modal&&CheckCollisionPointRec(mouse,r);
                    Color fill=enabled?(hover?Color{59,69,47,255}:primary?Color{48,59,37,255}:Color{34,42,34,255}):Color{29,33,30,255};
                    DrawRectangleRec(r,fill);
                    DrawRectangleLinesEx(r,1,enabled?(hover?accent:Color{73,83,63,255}):Color{48,54,46,255});
                    DrawRectangle(int(r.x),int(r.y),3,int(r.height),enabled?accent:Color{58,63,55,255});
                    drawCenteredText(label,r,16,enabled?ink:Color{102,109,96,255});
                };
                auto section=[&](const char* label,float x,float y,float w){
                    DrawText(label,int(x),int(y),15,muted);
                    float tw=MeasureText(label,15);
                    if(w>tw+14)DrawLine(int(x+tw+12),int(y+8),int(x+w),int(y+8),Color{65,75,58,255});
                };
                // ── Music / SFX / Survival toggles ──
                {
                    Vector2 musicPos = {42, 112}, sfxPos = {142, 112}, survPos = {224, 112};
                    bool musicClick    = drawCheckbox(mouse, hubClick, musicPos.x, musicPos.y, state.music_enabled, "Music");
                    bool sfxClick      = drawCheckbox(mouse, hubClick, sfxPos.x,   sfxPos.y,   state.sfx_enabled,   "SFX");
                    bool survivalClick = drawCheckbox(mouse, hubClick, survPos.x,  survPos.y,  survivalMode,        "Survival");

                    if (musicClick
    #ifndef __EMSCRIPTEN__
                        && !saveBrowser.is_open && !loadBrowser.is_open
    #endif
                       ) {
                        state.music_enabled = !state.music_enabled;
                        if (state.music_enabled) AudioManager::getInstance().playMusic("menu");
                        else AudioManager::getInstance().stopMusic();
                    }
                    if (sfxClick
    #ifndef __EMSCRIPTEN__
                        && !saveBrowser.is_open && !loadBrowser.is_open
    #endif
                       ) {
                        state.sfx_enabled = !state.sfx_enabled;
                        state.setSfxEnabled(state.sfx_enabled);
                    }
                    if (survivalClick
    #ifndef __EMSCRIPTEN__
                        && !saveBrowser.is_open && !loadBrowser.is_open
    #endif
                       ) {
                        survivalMode = !survivalMode;
                    }
                }

                hubButton(tutorialBtn,"INTERACTIVE TUTORIAL",olive);
                section("01 / QUICK PLAY",42,201,294);
                hubButton(easyBtn,"EASY",olive);
                hubButton(mediumBtn,"NORMAL",amber);
                hubButton(hardBtn,"HARD",Color{181,124,75,255});
                hubButton(nightmareBtn,"NIGHTMARE",rust);
                hubButton(unfairBtn,"UNFAIR",Color{155,65,58,255});
                section("02 / CHALLENGE FILES",42,410,294);
                hubButton(exportBtn,"Export .zom",olive);
                hubButton(importBtn,"Import .zom",olive);
                hubButton(startCustomBtn,"Start Imported Game",olive,hasImportedConfig,true);
                if(!ioMessage.empty()){
                    BeginScissorMode(390,76,962,24);
                    DrawText(ioMessage.c_str(),390,80,13,amber);
                    EndScissorMode();
                }
                hubButton(recordsBtn,"Survivor Records",olive);
                hubButton(creditsBtn,"Credits",muted);
#ifndef __EMSCRIPTEN__
                hubButton(quitGameBtn,"Quit Game",rust);
#endif
                DrawText("03 / CUSTOM OPERATION",390,38,25,ink);
                DrawText("Configure the battlefield and your starting resources.",390,69,14,muted);
                DrawText("SCROLL TO CONFIGURE",1152,69,12,muted);
                static float customScroll = 0.0f;
                static float customScrollMaxCache = 0.0f;
                if(presetApplied)customScroll=0.f;
                Rectangle scrollArea = { sliderX - 8, 104, sliderW + 16, 440 };
                if (!modal && CheckCollisionPointRec(mouse, scrollArea)) {
                    customScroll -= GetMouseWheelMove() * 30.0f;
                    customScroll = std::max(0.0f, std::min(customScroll, customScrollMaxCache));
                }

                float colAW = 424.0f; // left sub-column width (Map/Human/Weapons/Zombies)
                float colBX = sliderX + colAW + 40.0f; // right sub-column X (Terrain/Weather)
                float colBW = sliderW - colAW - 40.0f;

                DrawRectangleRec(scrollArea,Color{20,26,22,255});
                DrawRectangleLinesEx(scrollArea,1,Color{57,67,51,255});
                const bool scrollClick=hubClick&&CheckCollisionPointRec(mouse,scrollArea);
                const bool scrollDown=hubDown&&CheckCollisionPointRec(mouse,scrollArea);
                BeginScissorMode((int)scrollArea.x, (int)scrollArea.y, (int)scrollArea.width, (int)scrollArea.height);
                float baseY = scrollArea.y + 8.0f - customScroll;

                // A small local slider drawer bound to colA width so labels/tracks fit
                auto drawSliderW = [&](const char* label, int* val, int minV, int maxV, float x, float w, float y, Color barColor, art::Sprite sprite=art::Sprite::Count) {
                    if(sprite!=art::Sprite::Count)boardArt.draw(sprite,{x,y-4,24,24});
                    DrawText(label,int(x+(sprite==art::Sprite::Count?0:30)),int(y),15,ink);
                    const char* number=TextFormat("%d",*val);
                    DrawText(number,int(x+w-MeasureText(number,15)),int(y),15,olive);
                    Rectangle track = { x, y + 20, w, 7 };
                    DrawRectangleRec(track,Color{47,56,44,255});
                    float pct = (float)(*val - minV) / (float)(maxV - minV);
                    Rectangle fill = { x, y + 20, w * pct, 7 };
                    DrawRectangleRec(fill,Color{(unsigned char)((barColor.r+olive.r*2)/3),(unsigned char)((barColor.g+olive.g*2)/3),(unsigned char)((barColor.b+olive.b*2)/3),255});
                    float knobX = x + w * pct;
                    DrawRectangle(int(knobX)-3,int(y+17),6,13,ink);
                    if (scrollDown && CheckCollisionPointRec(mouse, Rectangle{x - 10, y, w + 20, 32})) {
                        float p = (mouse.x - x) / w;
                        p = std::max(0.0f, std::min(1.0f, p));
                        *val = minV + (int)std::round(p * (maxV - minV));
                    }
                };

                // ── COLUMN A: Map / Human / Weapons / Zombie counts ──
                float ay = baseY;
                section("MAP SIZE",sliderX,ay,colAW); ay += 24;
                static int savedManualMapW = state.active_config.map_width;
                static int savedManualMapH = state.active_config.map_height;
                if(presetApplied){savedManualMapW=state.active_config.map_width;savedManualMapH=state.active_config.map_height;}

                if (state.active_config.custom_map_mode) {
                    // Locked: map size always matches the custom_grid actual size
                    state.active_config.map_width  = (int)state.active_config.custom_grid.size();
                    state.active_config.map_height = state.active_config.custom_grid.empty() ? 0 : (int)state.active_config.custom_grid[0].size();

                    DrawText(TextFormat("Map Width: %d (locked - edit in Map Editor)", state.active_config.map_width), (int)sliderX, (int)ay, 14, Color{150,150,150,255});
                    Rectangle trackW = { sliderX, ay + 20, colAW, 7 };
                    DrawRectangleRounded(trackW, 0.5f, 4, Color{30,30,30,255});
                    ay += 42;

                    DrawText(TextFormat("Map Height: %d (locked - edit in Map Editor)", state.active_config.map_height), (int)sliderX, (int)ay, 14, Color{150,150,150,255});
                    Rectangle trackH = { sliderX, ay + 20, colAW, 7 };
                    DrawRectangleRounded(trackH, 0.5f, 4, Color{30,30,30,255});
                    ay += 42;
                } else {
                    state.active_config.map_width  = savedManualMapW;
                    state.active_config.map_height = savedManualMapH;
                    drawSliderW("Map Width", &state.active_config.map_width,
                                GameConstants::Difficulty::SliderBounds::MAP_WIDTH_MIN,
                                GameConstants::Difficulty::SliderBounds::MAP_WIDTH_MAX, sliderX, colAW, ay, Color{80,160,220,255}); ay += 42;
                    drawSliderW("Map Height", &state.active_config.map_height,
                                GameConstants::Difficulty::SliderBounds::MAP_HEIGHT_MIN,
                                GameConstants::Difficulty::SliderBounds::MAP_HEIGHT_MAX, sliderX, colAW, ay, Color{80,160,220,255}); ay += 42;
                    savedManualMapW = state.active_config.map_width;
                    savedManualMapH = state.active_config.map_height;
                }
                section("HUMAN STATUS",sliderX,ay,colAW); ay += 24;
                drawSliderW("Human HP", &state.active_config.human_hp,
                            GameConstants::Difficulty::SliderBounds::HUMAN_HP_MIN,
                            GameConstants::Difficulty::SliderBounds::HUMAN_HP_MAX, sliderX, colAW, ay, Color{220,180,60,255}); ay += 42;
                drawSliderW("Initial Stamina", &state.active_config.initial_stamina,
                            GameConstants::Difficulty::SliderBounds::INITIAL_STAMINA_MIN,
                            GameConstants::Difficulty::SliderBounds::INITIAL_STAMINA_MAX, sliderX, colAW, ay, Color{220,180,60,255}); ay += 42;
                drawSliderW("Turn Limit", &state.active_config.turn_limit,
                            GameConstants::Difficulty::SliderBounds::TURN_LIMIT_MIN,
                            GameConstants::Difficulty::SliderBounds::TURN_LIMIT_MAX, sliderX, colAW, ay, Color{220,180,60,255}); ay += 42;

                // ── Human Spawn Position ─────────────────────────────────────────
                // Clamp stored coords to current map bounds whenever the map size changes
                state.active_config.custom_human_pos.x = std::max(0, std::min(state.active_config.map_width  - 1, state.active_config.custom_human_pos.x));
                state.active_config.custom_human_pos.y = std::max(0, std::min(state.active_config.map_height - 1, state.active_config.custom_human_pos.y));

                // Disable manual position when custom map is active (Map Editor owns it)
                bool humanPosLocked = state.active_config.custom_map_mode;

                // "Manual" checkbox — greyed out when locked
                bool humanPosClick = drawCheckbox(mouse, scrollClick && !humanPosLocked,
                                                  sliderX, ay,
                                                  state.active_config.custom_human_pos_set && !humanPosLocked,
                                                  humanPosLocked ? "Manual Spawn Position (set in Map Editor)"
                                                                 : "Manual Spawn Position");
                if (humanPosClick)
                    state.active_config.custom_human_pos_set = !state.active_config.custom_human_pos_set;
                ay += 28;

                if (state.active_config.custom_human_pos_set && !humanPosLocked) {
                    // +/- number boxes for X and Y (1-indexed for display)
                    const float BOX_W = 28.0f, BOX_H = 24.0f, BTN_W = 22.0f;
                    const float SPACING = 14.0f;
                    Color dimGray  = {50, 50, 54, 255};
                    Color btnColor = {70, 90, 70, 255};
                    Color lblColor = {200, 220, 200, 255};

                    auto drawNumBox = [&](const char* label, int* val, int minV, int maxV, float x, float y) {
                        // label
                        DrawText(label, (int)x, (int)(y + 5), 14, lblColor);
                        float cx = x + MeasureText(label, 14) + 8.0f;
                        // minus button
                        Rectangle minusBtn = {cx, y, BTN_W, BOX_H};
                        DrawRectangleRec(minusBtn, btnColor);
                        drawCenteredText("-", minusBtn, 16, WHITE);
                        // value box
                        Rectangle valBox = {cx + BTN_W + 2, y, BOX_W + 8, BOX_H};
                        DrawRectangleRec(valBox, dimGray);
                        DrawRectangleLinesEx(valBox, 1, {90, 90, 90, 255});
                        drawCenteredText(TextFormat("%d", *val + 1), valBox, 14, WHITE); // +1 for 1-indexed display
                        // plus button
                        Rectangle plusBtn = {cx + BTN_W + 2 + BOX_W + 8 + 2, y, BTN_W, BOX_H};
                        DrawRectangleRec(plusBtn, btnColor);
                        drawCenteredText("+", plusBtn, 16, WHITE);

                        if (scrollClick) {
                            if (CheckCollisionPointRec(mouse, minusBtn) && *val > minV) (*val)--;
                            if (CheckCollisionPointRec(mouse, plusBtn)  && *val < maxV) (*val)++;
                        }
                    };

                    float bx = sliderX + 12.0f;
                    drawNumBox("X:", &state.active_config.custom_human_pos.x,
                               0, state.active_config.map_width  - 1, bx, ay);
                    bx += MeasureText("X:", 14) + 8.0f + BTN_W + 2 + BOX_W + 8 + 2 + BTN_W + SPACING + 20.0f;
                    drawNumBox("Y:", &state.active_config.custom_human_pos.y,
                               0, state.active_config.map_height - 1, bx, ay);
                    ay += 30;
                }
                ay += 8; // gap before Weapons

                section("WEAPONS",sliderX,ay,colAW); ay += 24;
                drawSliderW("Pistol Ammo", &state.active_config.pistol_ammo,
                            GameConstants::Difficulty::SliderBounds::PISTOL_AMMO_MIN,
                            GameConstants::Difficulty::SliderBounds::PISTOL_AMMO_MAX, sliderX, colAW, ay, Color{200,120,60,255}, art::Sprite::Pistol); ay += 42;
                drawSliderW("Shotgun Ammo", &state.active_config.shotgun_ammo,
                            GameConstants::Difficulty::SliderBounds::SHOTGUN_AMMO_MIN,
                            GameConstants::Difficulty::SliderBounds::SHOTGUN_AMMO_MAX, sliderX, colAW, ay, Color{200,120,60,255}, art::Sprite::Shotgun); ay += 42;
                drawSliderW("Warp Ammo", &state.active_config.warp_charges,
                            GameConstants::Difficulty::SliderBounds::WARP_CHARGES_MIN,
                            GameConstants::Difficulty::SliderBounds::WARP_CHARGES_MAX, sliderX, colAW, ay, Color{200,120,60,255}, art::Sprite::Warp); ay += 42;
                drawSliderW("Grenades", &state.active_config.grenades,
                            GameConstants::Difficulty::SliderBounds::GRENADES_MIN,
                            GameConstants::Difficulty::SliderBounds::GRENADES_MAX, sliderX, colAW, ay, Color{200,120,60,255}, art::Sprite::Grenade); ay += 42;
                drawSliderW("Molotovs", &state.active_config.molotovs,
                            GameConstants::Difficulty::SliderBounds::MOLOTOVS_MIN,
                            GameConstants::Difficulty::SliderBounds::MOLOTOVS_MAX, sliderX, colAW, ay, Color{200,120,60,255}, art::Sprite::Molotov); ay += 42;
                drawSliderW("Mines", &state.active_config.mines,
                            GameConstants::Difficulty::SliderBounds::MINES_MIN,
                            GameConstants::Difficulty::SliderBounds::MINES_MAX, sliderX, colAW, ay, Color{200,120,60,255}, art::Sprite::Mine); ay += 42;
                drawSliderW("Bait", &state.active_config.bait, 0, 5, sliderX, colAW, ay, Color{200,120,60,255}, art::Sprite::Bait); ay += 50;

                int available = state.calculate_available_spawn_cells();
                int totalZoms = state.active_config.count_normal + state.active_config.count_fast +
                                state.active_config.count_exploding + state.active_config.count_vampire +
                                state.active_config.count_sick + state.active_config.count_corruptor;
                bool overflow = !state.is_zombie_count_valid();

                // ── COLUMN B: Terrain ratios + Weather probabilities (multi-slider bars) ──
                float by = baseY;

                // Generic N-segment multi-slider: one bar, N-1 draggable internal knobs,
                // segments always sum to 100. `values` and `colors` must have `n` entries.
                // Returns nothing; mutates `values` in place. `activeKnobId` disambiguates
                // multiple multi-sliders sharing the same static drag-state variable.
                auto drawMultiSlider = [&](int* values[], Color colors[], const char* labels[], int n,
                                           float x, float w, float y, int barId) {
                    static int activeKnob = -1;
                    static int activeBarId = -1;

                    float barH = 14.0f;
                    Rectangle bar = { x, y, w, barH };
                    DrawRectangleRec(bar, Color{25,25,28,255});

                    // Compute cumulative breakpoints p[0..n] where p[0]=0, p[n]=100
                    std::vector<int> p(n + 1);
                    p[0] = 0;
                    for (int i = 0; i < n; ++i) p[i+1] = p[i] + *values[i];

                    bool hovered = CheckCollisionPointRec(mouse, Rectangle{x, y - 6, w, barH + 12});
                    bool mouseDownHere = scrollDown &&
                                          CheckCollisionPointRec(mouse, Rectangle{x, y - 6, w, barH + 12});

                    if (mouseDownHere && (activeBarId != barId || activeKnob == -1) && scrollClick) {
                        float clickPct = (mouse.x - x) / w * 100.0f;
                        clickPct = std::max(0.0f, std::min(100.0f, clickPct));
                        int nearest = 1; float bestDist = 1e9f;
                        for (int i = 1; i < n; ++i) {
                            float d = fabsf(clickPct - p[i]);
                            if (d < bestDist) { bestDist = d; nearest = i; }
                        }
                        activeKnob = nearest;
                        activeBarId = barId;
                    }
                    if (!scrollDown) { if (activeBarId == barId) activeKnob = -1; }

                    if (activeBarId == barId && activeKnob >= 1 && activeKnob < n && scrollDown) {
                        float pct = (mouse.x - x) / w * 100.0f;
                        pct = std::max(0.0f, std::min(100.0f, pct));
                        int newVal = (int)std::round(pct);
                        newVal = std::max(p[activeKnob - 1] + 1, std::min(p[activeKnob + 1] - 1, newVal));
                        p[activeKnob] = newVal;
                    }
                    // Rebuild values from breakpoints
                    for (int i = 0; i < n; ++i) *values[i] = p[i+1] - p[i];

                    // Draw segments
                    for (int i = 0; i < n; ++i) {
                        float sx = x + w * (p[i] / 100.0f);
                        float ex = x + w * (p[i+1] / 100.0f);
                        DrawRectangle((int)sx, (int)y, (int)std::max(1.0f, ex - sx), (int)barH, colors[i]);
                    }
                    DrawRectangleLinesEx(bar, 1, Color{20,20,20,200});

                    // Draw internal knobs
                    for (int i = 1; i < n; ++i) {
                        float kx = x + w * (p[i] / 100.0f);
                        bool isActive = (activeBarId == barId && activeKnob == i);
                        Color kc = isActive ? Color{255,215,25,255} : WHITE;
                        DrawRectangle((int)kx - 3, (int)y - 3, 6, (int)barH + 6, kc);
                    }
                };

                bool terrainRatioLocked = state.active_config.custom_map_mode;
                DrawText("Terrain Ratios (sum = 100%)", (int)colBX, (int)by,
                         16, terrainRatioLocked ? Color{110,110,60,255} : amber);
                if (terrainRatioLocked) {
                    DrawText("(locked - using Custom Map)", (int)colBX + 260, (int)by + 2, 13, Color{200,200,80,255});
                }
                by += 26;
                {
                    int* tv[5] = { &state.active_config.ratio_dirt, &state.active_config.ratio_wall,
                                   &state.active_config.ratio_water, &state.active_config.ratio_forest,
                                   &state.active_config.ratio_ice };
                    Color tcFull[5] = { {105,60,35,255}, {60,62,66,255}, {35,75,115,255}, {34,110,48,255}, {160,210,240,255} };
                    Color tc[5];
                    for (int i = 0; i < 5; ++i) {
                        tc[i] = terrainRatioLocked
                            ? Color{ (unsigned char)(tcFull[i].r/3), (unsigned char)(tcFull[i].g/3), (unsigned char)(tcFull[i].b/3), 255 }
                            : tcFull[i];
                    }
                    const char* tl[5] = { "Dirt", "Wall", "Water", "Grass", "Ice" };
                    const art::Sprite ts[]={art::Sprite::Dirt,art::Sprite::Wall,art::Sprite::Water,art::Sprite::Forest,art::Sprite::Ice};

                    if (terrainRatioLocked) {
                        // Draw a disabled, non-interactive bar
                        float barW = colBW;
                        float barH = 14.0f;
                        Rectangle disBar = { colBX, by, barW, barH };
                        DrawRectangleRec(disBar, Color{25,25,28,255});
                        float pAcc = 0.0f;
                        for (int i = 0; i < 5; ++i) {
                            float segW = barW * (*tv[i] / 100.0f);
                            DrawRectangle((int)(colBX + pAcc), (int)by, (int)segW, (int)barH, tc[i]);
                            pAcc += segW;
                        }
                        DrawRectangleLinesEx(disBar, 1, Color{20,20,20,200});
                    } else {
                        drawMultiSlider(tv, tc, tl, 5, colBX, colBW, by, 1001);
                    }
                    by += 34;
                    // Legend, 3-per-row
                    float legW = colBW / 3.0f;
                    Color legTextCol = terrainRatioLocked ? Color{110,110,110,255} : RAYWHITE;
                    for (int i = 0; i < 5; ++i) {
                        float lx = colBX + (i % 3) * legW;
                        float ly = by + (i / 3) * 30.0f;
                        boardArt.draw(ts[i],{lx,ly,24,24},0,terrainRatioLocked?Color{130,130,130,255}:WHITE);
                        DrawRectangle(int(lx),int(ly+24),24,2,tc[i]);
                        DrawText(TextFormat("%s: %d%%", tl[i], *tv[i]), (int)lx + 29, (int)ly+5, 13, legTextCol);
                    }
                    by += 30.0f * 2 + 12;
                }

                // ── Enable Environment Events checkbox ──
                bool enableEnvClick = drawCheckbox(mouse, scrollClick, colBX, by, state.active_config.enable_environment, "Enable Environment Events");
                if (enableEnvClick) {
                    state.active_config.enable_environment = !state.active_config.enable_environment;
                }
                by += 32;

                DrawText("Weather Probabilities (sum = 100%)", (int)colBX, (int)by,
                         16, state.active_config.enable_environment ? amber : Color{90,85,60,255});
                by += 26;
                {
                    int* wv[7] = { &state.active_config.env_prob_clear, &state.active_config.env_prob_wind,
                                   &state.active_config.env_prob_rain, &state.active_config.env_prob_clouds,
                                   &state.active_config.env_prob_lightning, &state.active_config.env_prob_heatwave,
                                   &state.active_config.env_prob_blizzard };
                    Color wcFull[7] = { {120,190,230,255}, {200,220,90,255}, {40,110,210,255}, {70,70,80,255},
                                        {255,230,40,255}, {235,110,30,255}, {200,240,255,255} };
                    Color wc[7];
                    bool envOn = state.active_config.enable_environment;
                    for (int i = 0; i < 7; ++i) {
                        wc[i] = envOn ? wcFull[i] : Color{ (unsigned char)(wcFull[i].r/3), (unsigned char)(wcFull[i].g/3), (unsigned char)(wcFull[i].b/3), 255 };
                    }
                    const char* wl[7] = { "Clear", "Wind", "Rain", "Dark Clouds", "Lightning", "Heatwave", "Blizzard" };
                    const art::Sprite ws[]={art::Sprite::WeatherClear,art::Sprite::WeatherWind,art::Sprite::WeatherRain,art::Sprite::WeatherCloud,art::Sprite::WeatherLightning,art::Sprite::WeatherHeat,art::Sprite::WeatherSnow};
                    if (envOn) {
                        drawMultiSlider(wv, wc, wl, 7, colBX, colBW, by, 1002);
                    } else {
                        // Draw a disabled, non-interactive bar
                        Rectangle disBar = { colBX, by, colBW, 14.0f };
                        DrawRectangleRec(disBar, Color{25,25,28,255});
                        float pAcc = 0.0f;
                        for (int i = 0; i < 7; ++i) {
                            float segW = colBW * (*wv[i] / 100.0f);
                            DrawRectangle((int)(colBX + pAcc), (int)by, (int)segW, 14, wc[i]);
                            pAcc += segW;
                        }
                        DrawRectangleLinesEx(disBar, 1, Color{20,20,20,200});
                    }
                    by += 34;
                    float legW = colBW / 3.0f;
                    Color legTextCol = envOn ? RAYWHITE : Color{110,110,110,255};
                    for (int i = 0; i < 7; ++i) {
                        float lx = colBX + (i % 3) * legW;
                        float ly = by + (i / 3) * 30.0f;
                        boardArt.draw(ws[i],{lx,ly,24,24},0,envOn?WHITE:Color{130,130,130,255});
                        DrawRectangle(int(lx),int(ly+24),24,2,wc[i]);
                        DrawText(TextFormat("%s: %d%%", wl[i], *wv[i]), (int)lx + 29, (int)ly+5, 13, legTextCol);
                    }
                    by += 30.0f * 3 + 16;
                }

                // ── Zombie Counts (moved here, below Weather) ──
                bool zombieCountsLocked = state.active_config.custom_map_mode && !state.active_config.custom_zombie_spawns.empty();

                section("ZOMBIE COUNTS",colBX,by,colBW);
                if (zombieCountsLocked) {
                    DrawText("(locked - set via Map Editor)", (int)colBX + 160, (int)by + 2, 13, Color{200,200,80,255});
                }
                by += 24;

                if (zombieCountsLocked) {
                    auto drawLockedSliderW = [&](const char* label, int val, int minV, int maxV, float x, float w, float y, Color barColor, art::Sprite sprite) {
                        boardArt.draw(sprite,{x,y-4,24,24},0,Color{150,150,150,255});
                        DrawText(TextFormat("%s: %d", label, val), (int)x+30, (int)y, 14, Color{150,150,150,255});
                        Rectangle track = { x, y + 20, w, 7 };
                        DrawRectangleRounded(track, 0.5f, 4, Color{30,30,30,255});
                        float pct = (maxV > minV) ? (float)(val - minV) / (float)(maxV - minV) : 0.0f;
                        Rectangle fill = { x, y + 20, w * pct, 7 };
                        Color dim = { (unsigned char)(barColor.r/2), (unsigned char)(barColor.g/2), (unsigned char)(barColor.b/2), 255 };
                        DrawRectangleRounded(fill, 0.5f, 4, dim);
                    };
                    drawLockedSliderW("Clever Zombies", state.active_config.count_normal, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_CLEVER_MAX, colBX, colBW, by, Color{45,175,90,255}, art::Sprite::Clever); by += 42;
                    drawLockedSliderW("Fast Sprinters", state.active_config.count_fast, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_FAST_MAX, colBX, colBW, by, Color{55,168,255,255}, art::Sprite::Fast); by += 42;
                    drawLockedSliderW("Volatile Exploders", state.active_config.count_exploding, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_EXPLODING_MAX, colBX, colBW, by, Color{230,140,20,255}, art::Sprite::Exploder); by += 42;
                    drawLockedSliderW("Vampiric Draculas", state.active_config.count_vampire, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_VAMPIRE_MAX, colBX, colBW, by, Color{170,50,170,255}, art::Sprite::Vampire); by += 42;
                    drawLockedSliderW("Sick Carriers", state.active_config.count_sick, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_SICK_MAX, colBX, colBW, by, Color{210,190,65,255}, art::Sprite::Sick); by += 42;
                    drawLockedSliderW("Corruptors", state.active_config.count_corruptor, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_CORRUPTOR_MAX, colBX, colBW, by, Color{0,210,190,255}, art::Sprite::Corruptor); by += 42;
                } else {
                    drawSliderW("Clever Zombies", &state.active_config.count_normal, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_CLEVER_MAX, colBX, colBW, by, Color{45,175,90,255}, art::Sprite::Clever); by += 42;
                    drawSliderW("Fast Sprinters", &state.active_config.count_fast, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_FAST_MAX, colBX, colBW, by, Color{55,168,255,255}, art::Sprite::Fast); by += 42;
                    drawSliderW("Volatile Exploders", &state.active_config.count_exploding, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_EXPLODING_MAX, colBX, colBW, by, Color{230,140,20,255}, art::Sprite::Exploder); by += 42;
                    drawSliderW("Vampiric Draculas", &state.active_config.count_vampire, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_VAMPIRE_MAX, colBX, colBW, by, Color{170,50,170,255}, art::Sprite::Vampire); by += 42;
                    drawSliderW("Sick Carriers", &state.active_config.count_sick, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_SICK_MAX, colBX, colBW, by, Color{210,190,65,255}, art::Sprite::Sick); by += 42;
                    drawSliderW("Corruptors", &state.active_config.count_corruptor, 0,
                                GameConstants::Difficulty::SliderBounds::COUNT_CORRUPTOR_MAX, colBX, colBW, by, Color{0,210,190,255}, art::Sprite::Corruptor); by += 42;
                }

                available = state.calculate_available_spawn_cells();
                totalZoms = state.active_config.count_normal + state.active_config.count_fast +
                            state.active_config.count_exploding + state.active_config.count_vampire +
                            state.active_config.count_sick + state.active_config.count_corruptor;
                overflow = !state.is_zombie_count_valid();
                DrawText(TextFormat("Spawn tiles: %d | Zombies: %d", available, totalZoms),
                         (int)colBX, (int)by, 13, overflow ? Color{255,80,80,255} : Color{160,160,160,255});
                by += 30;

                // ── Spawn Shield checkbox (column A, below zombie counts) ──
                if (state.active_config.custom_map_mode) {
                    state.active_config.spawn_shield = false;
                    drawCheckbox(mouse, false, sliderX, ay, false, "Spawn Shield (disabled with Custom Map)");
                } else {
                    bool spawnShieldClick = drawCheckbox(mouse, scrollClick, sliderX, ay, state.active_config.spawn_shield, "Spawn Shield (safe 5x5 zone)");
                    if (spawnShieldClick) {
                        state.active_config.spawn_shield = !state.active_config.spawn_shield;
                    }
                }
                ay += 32;

                // ── Fixed Stamina checkbox (column A, below Spawn Shield) ──
                bool fixedStamClick = drawCheckbox(mouse, scrollClick, sliderX, ay, state.active_config.fixed_stamina, "Fixed Stamina (no random roll)");
                if (fixedStamClick) {
                    state.active_config.fixed_stamina = !state.active_config.fixed_stamina;
                }
                ay += 32;

                float contentBottom = std::max(ay, by) + 10.0f;
                EndScissorMode();

                // contentBottom was computed with baseY = 68 - customScroll already applied,
                // so convert back to an absolute content height independent of current scroll.
                float contentHeight = contentBottom + customScroll - scrollArea.y;
                float maxScroll = std::max(0.0f, contentHeight - scrollArea.height);
                customScroll = std::max(0.0f, std::min(customScroll, maxScroll));
                customScrollMaxCache = maxScroll;
                if (maxScroll > 0.0f) {
                    float barH = scrollArea.height * (scrollArea.height / contentHeight);
                    float barY = scrollArea.y + (customScroll / maxScroll) * (scrollArea.height - barH);
                    DrawRectangle((int)(scrollArea.x + scrollArea.width - 6), (int)barY, 5, (int)barH, olive);
                }

                // ── Fixed controls below the scroll area (always visible) ──
                float fixedY = scrollArea.y + scrollArea.height + 12.0f;

                // Custom Map checkbox + Open Editor button
                static int savedManualCount[6] = {-1,-1,-1,-1,-1,-1}; // -1 = chưa lưu lần nào
                static bool customMapEverInitialized = false;
                if(presetApplied)customMapEverInitialized=false;
                auto syncCountsFromSpawns = [&]() {
                    int c[6] = {0,0,0,0,0,0};
                    for (const auto& zs : state.active_config.custom_zombie_spawns) {
                        switch (zs.type) {
                            case ZombieType::Clever:     c[0]++; break;
                            case ZombieType::Fast:       c[1]++; break;
                            case ZombieType::Exploding:  c[2]++; break;
                            case ZombieType::Vampire:    c[3]++; break;
                            case ZombieType::Sick:       c[4]++; break;
                            case ZombieType::Corruptor:  c[5]++; break;
                        }
                    }
                    state.active_config.count_normal     = c[0];
                    state.active_config.count_fast       = c[1];
                    state.active_config.count_exploding  = c[2];
                    state.active_config.count_vampire    = c[3];
                    state.active_config.count_sick       = c[4];
                    state.active_config.count_corruptor  = c[5];
                };

                bool customMapClick = drawCheckbox(mouse, hubClick, sliderX, fixedY, state.active_config.custom_map_mode, "Use Custom Map");
                if (customMapClick) {
                    bool wasOn = state.active_config.custom_map_mode;
                    state.active_config.custom_map_mode = !wasOn;
                    if (!wasOn) {
                        // Turning ON custom map — only reinitialize from Main Menu sliders the FIRST time ever
                        if (!customMapEverInitialized) {
                            state.active_config.custom_grid.assign(state.active_config.map_width,
                                std::vector<Terrain>(state.active_config.map_height, Terrain::Dirt));
                            state.active_config.custom_zombie_spawns.clear();
                            state.active_config.custom_human_pos_set = false;
                            customMapEverInitialized = true;
                        }
                        if (!state.active_config.custom_zombie_spawns.empty()) {
                            syncCountsFromSpawns();
                        }
                    } else {
                        // Turning OFF custom map — restore manual counts if we saved any
                        if (savedManualCount[0] >= 0) {
                            state.active_config.count_normal     = savedManualCount[0];
                            state.active_config.count_fast       = savedManualCount[1];
                            state.active_config.count_exploding  = savedManualCount[2];
                            state.active_config.count_vampire    = savedManualCount[3];
                            state.active_config.count_sick       = savedManualCount[4];
                            state.active_config.count_corruptor  = savedManualCount[5];
                        }
                    }
                }

                // Whenever the slider is unlocked (custom map off, or on but no manual zombie spawns yet),
                // keep tracking the player's manually-adjusted counts so we can restore them later.
                if (!state.active_config.custom_map_mode || state.active_config.custom_zombie_spawns.empty()) {
                    savedManualCount[0] = state.active_config.count_normal;
                    savedManualCount[1] = state.active_config.count_fast;
                    savedManualCount[2] = state.active_config.count_exploding;
                    savedManualCount[3] = state.active_config.count_vampire;
                    savedManualCount[4] = state.active_config.count_sick;
                    savedManualCount[5] = state.active_config.count_corruptor;
                }
                if (state.active_config.custom_map_mode) {
                    Rectangle editorBtn = { sliderX + 230, fixedY - 3, 200, 28 };
                    hubButton(editorBtn,"Open Map Editor",amber);
                    if (hubClick && CheckCollisionPointRec(mouse, editorBtn)) {
                        state.current_scene = GameScene::MapEditor;
                    }
                }

                Rectangle launchBtn = { sliderX, fixedY + 33, sliderW, 34 };
                hubButton(launchBtn,overflow?"TOO MANY ZOMBIES":"LAUNCH GAME",olive,!overflow,true);
                if (!overflow && hubClick && CheckCollisionPointRec(mouse, launchBtn)) {
                    survivalWave=0;survivalKills=0;waveKills=0;waveKillsCounted=false;endMusicPlayed=false;
                    beginRecord(false);summaryTurn=0;showHistory=false;state.init_game();
                    centerViewOnHuman();
                    state.current_scene = GameScene::Playing;
                    AudioManager::getInstance().playMusic("battle");
                }

                // ── File Browser popups (Save / Load .zom) ──
    #ifndef __EMSCRIPTEN__
                drawFileBrowser(saveBrowser, "Save Challenge File (.zom)");
                drawFileBrowser(loadBrowser, "Load Challenge File (.zom)");

                if (showConfirmExitGame) {
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 150});
                    Rectangle popup = { GetScreenWidth()/2.0f - 240, GetScreenHeight()/2.0f - 90, 480, 180 };
                    DrawRectangleRec(popup, Color{25,31,27,255});
                    DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});
                    DrawText("Are you sure you want to quit the game?", (int)popup.x + 20, (int)popup.y + 30, 16, RAYWHITE);

                    Rectangle yesBtn = { popup.x + 40,  popup.y + 110, 180, 40 };
                    Rectangle noBtn  = { popup.x + 260, popup.y + 110, 180, 40 };
                    DrawRectangleRec(yesBtn, Color{34,42,34,255}); DrawRectangleLinesEx(yesBtn,1,Color{67,78,59,255});
                    drawCenteredText("Yes, Quit Game", yesBtn, 16, WHITE);
                    DrawRectangleRec(noBtn, Color{34,42,34,255}); DrawRectangleLinesEx(noBtn,1,Color{67,78,59,255});
                    drawCenteredText("Cancel", noBtn, 16, WHITE);

    #ifndef __EMSCRIPTEN__
                    if (mouseClicked && CheckCollisionPointRec(mouse, yesBtn)) {
                        shouldQuit = true;
                        showConfirmExitGame = false;
                    } else if (mouseClicked && CheckCollisionPointRec(mouse, noBtn)) {
    #else
                    if (mouseClicked && CheckCollisionPointRec(mouse, noBtn)) {
    #endif
                        showConfirmExitGame = false;
                    }
                }

    #endif // !__EMSCRIPTEN__
                if (showImportWarnPopup) {
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 160});

                    const float PW = 660.0f, PH = 480.0f;
                    Rectangle popup = {
                        GetScreenWidth()  / 2.0f - PW / 2.0f,
                        GetScreenHeight() / 2.0f - PH / 2.0f,
                        PW, PH
                    };
                    DrawRectangleRec(popup, Color{25,31,27,255});
                    DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});

                    // ── Title ────────────────────────────────────────────────────
                    DrawText("Import Compatibility Check",
                             (int)(popup.x + 20), (int)(popup.y + 14), 19, Color{255, 210, 80, 255});

                    // File version line
                    std::string verLine;
                    if (pendingImportAnalysis.has_version)
                        verLine = "File version: " + pendingImportAnalysis.file_version +
                                  (pendingImportAnalysis.version_match ? "  (matches current)" : "  (DIFFERENT from current)");
                    else
                        verLine = "File version: not found";
                    Color verColor = pendingImportAnalysis.version_match
                        ? Color{130, 220, 130, 255} : Color{255, 130, 80, 255};
                    DrawText(verLine.c_str(), (int)(popup.x + 20), (int)(popup.y + 42), 14, verColor);

                    // ── Scrollable content area ──────────────────────────────────
                    const float SCROLL_W = 8.0f;
                    const float BTN_AREA = 58.0f;
                    const int   FONT_SZ  = 14;
                    Rectangle contentBox = {
                        popup.x + 12,
                        popup.y + 66,
                        PW - 24 - SCROLL_W - 4,
                        PH - 66 - BTN_AREA
                    };
                    DrawRectangleRec(contentBox, Color{15, 15, 18, 200});

                    // ── Build content lines with word-wrap ───────────────────────
                    struct WarnLine { std::string text; Color color; bool isBlank; };
                    std::vector<WarnLine> lines;

                    // Word-wrap a single string into multiple WarnLine entries.
                    // `indent` is prepended to continuation lines (for bullet items).
                    const float TEXT_MAX_W = contentBox.width - 16.0f; // usable width inside padding
                    auto pushWrapped = [&](const std::string& text, Color col, const std::string& indent = "") {
                        if (text.empty()) { lines.push_back({"", col, true}); return; }
                        std::string remaining = text;
                        bool first = true;
                        while (!remaining.empty()) {
                            std::string prefix = first ? "" : indent;
                            // Find how many characters fit on this line
                            std::string candidate = prefix;
                            size_t lastSpace = std::string::npos;
                            size_t i = 0;
                            // Walk word by word
                            std::istringstream ss(remaining);
                            std::string word;
                            std::string built = prefix;
                            std::string accepted = prefix;
                            bool any = false;
                            while (ss >> word) {
                                std::string trial = any ? (built + " " + word) : (built + word);
                                if (MeasureText(trial.c_str(), FONT_SZ) <= (int)TEXT_MAX_W) {
                                    built = trial;
                                    accepted = built;
                                    any = true;
                                    // advance remaining past this word
                                } else {
                                    break;
                                }
                            }
                            // If nothing fit even one word, force-break the word
                            if (!any) {
                                // force at least one char
                                std::string forced = prefix;
                                for (char c : remaining) {
                                    std::string t = forced + c;
                                    if (MeasureText(t.c_str(), FONT_SZ) > (int)TEXT_MAX_W && forced.size() > prefix.size()) break;
                                    forced = t;
                                }
                                accepted = forced;
                            }
                            lines.push_back({accepted, col, false});
                            // Strip accepted content from remaining (minus the prefix)
                            std::string stripped = accepted.substr(prefix.size());
                            size_t pos = remaining.find(stripped);
                            if (pos != std::string::npos)
                                remaining = remaining.substr(pos + stripped.size());
                            else
                                remaining.clear();
                            // trim leading space
                            while (!remaining.empty() && remaining[0] == ' ') remaining.erase(0, 1);
                            first = false;
                        }
                    };

                    auto pushSection = [&](const std::string& header, Color hcol,
                                           const std::vector<std::string>& items, Color icol,
                                           const std::string& bulletPrefix) {
                        pushWrapped(header, hcol);
                        for (const auto& item : items)
                            pushWrapped(bulletPrefix + item, icol, "      "); // continuation indent
                        lines.push_back({"", RAYWHITE, true});
                    };

                    if (!pendingImportAnalysis.missing_fields.empty())
                        pushSection("Expected fields NOT found in file (defaults will be used):",
                                    Color{255, 190, 60, 255},
                                    pendingImportAnalysis.missing_fields,
                                    Color{255, 220, 140, 255}, "  - ");

                    if (!pendingImportAnalysis.unknown_fields.empty())
                        pushSection("Unknown fields in file (will be ignored):",
                                    Color{160, 160, 255, 255},
                                    pendingImportAnalysis.unknown_fields,
                                    Color{190, 190, 220, 255}, "  - ");

                    if (!pendingImportAnalysis.sanity_warnings.empty())
                        pushSection("Value sanity errors (defaults will be used):",
                                    Color{255, 100, 100, 255},
                                    pendingImportAnalysis.sanity_warnings,
                                    Color{255, 160, 160, 255}, "  ! ");

                    if (pendingImportAnalysis.missing_fields.empty() &&
                        pendingImportAnalysis.unknown_fields.empty() &&
                        pendingImportAnalysis.sanity_warnings.empty()) {
                        pushWrapped("No compatibility issues found.", Color{130, 220, 130, 255});
                        lines.push_back({"", RAYWHITE, true});
                    }

                    pushWrapped("Missing fields and invalid ratios will use default values.", Color{200, 200, 200, 255});
                    pushWrapped("Proceed with import?", RAYWHITE);

                    // ── Scroll & render ──────────────────────────────────────────
                    const float LINE_H  = (float)(FONT_SZ + 5);
                    float contentH  = lines.size() * LINE_H + 8.0f;
                    float maxScroll = std::max(0.0f, contentH - contentBox.height);

                    if (CheckCollisionPointRec(mouse, contentBox))
                        importWarnScroll -= GetMouseWheelMove() * LINE_H * 2;
                    importWarnScroll = std::max(0.0f, std::min(importWarnScroll, maxScroll));

                    BeginScissorMode((int)contentBox.x, (int)contentBox.y,
                                     (int)contentBox.width, (int)contentBox.height);
                    float ly = contentBox.y + 6.0f - importWarnScroll;
                    for (const auto& wl : lines) {
                        if (!wl.isBlank && ly + LINE_H > contentBox.y && ly < contentBox.y + contentBox.height)
                            DrawText(wl.text.c_str(), (int)(contentBox.x + 8), (int)ly, FONT_SZ, wl.color);
                        ly += LINE_H;
                    }
                    EndScissorMode();

                    // Scrollbar (always shown when content overflows)
                    if (maxScroll > 0) {
                        float trackX = contentBox.x + contentBox.width + 2;
                        float barH   = std::max(16.0f, contentBox.height * (contentBox.height / contentH));
                        float barY   = contentBox.y + (importWarnScroll / maxScroll) * (contentBox.height - barH);
                        DrawRectangle((int)trackX, (int)contentBox.y, (int)SCROLL_W, (int)contentBox.height,
                                      Color{30, 30, 30, 200});
                        DrawRectangle((int)trackX, (int)barY, (int)SCROLL_W, (int)barH,
                                      Color{140, 140, 140, 220});
                    }

                    // ── Buttons ──────────────────────────────────────────────────
                    Rectangle yesBtn = { popup.x + 50,            popup.y + PH - 50, 220, 36 };
                    Rectangle noBtn  = { popup.x + PW - 50 - 220, popup.y + PH - 50, 220, 36 };
                    DrawRectangleRec(yesBtn, Color{34,42,34,255}); DrawRectangleLinesEx(yesBtn,1,Color{67,78,59,255});
                    drawCenteredText("Yes, Import Anyway", yesBtn, 15, WHITE);
                    DrawRectangleRec(noBtn, Color{34,42,34,255}); DrawRectangleLinesEx(noBtn,1,Color{67,78,59,255});
                    drawCenteredText("Cancel", noBtn, 15, WHITE);

                    if (importWarnJustOpened) {
                        importWarnJustOpened = false;
                    } else if (mouseClicked && CheckCollisionPointRec(mouse, yesBtn)) {
    #ifndef __EMSCRIPTEN__
                        bool ok = state.import_challenge_file(pendingImportPath);
                        ioMessage = ok ? ("Imported " + fs::path(pendingImportPath).filename().string()) : "Import failed!";
    #else
                        bool ok = state.deserialize_from_string(g_wasm_import_content);
                        g_wasm_import_content.clear();
                        ioMessage = ok ? "Import successful! Click 'Start Imported Game'." : "Import failed!";
    #endif
                        ioMessageTimer = 3.0f;
                        hasImportedConfig = ok;
                        showImportWarnPopup = false;
                        suppressNextClick = true;
                    } else if (mouseClicked && CheckCollisionPointRec(mouse, noBtn)) {
    #ifdef __EMSCRIPTEN__
                        g_wasm_import_content.clear();
    #endif
                        showImportWarnPopup = false;
                        suppressNextClick = true;
                    }
                }

                if (showCredits) {
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 150});
                    Rectangle cpopup = { GetScreenWidth()/2.0f - 260, GetScreenHeight()/2.0f - 140, 520, 280 };
                    DrawRectangleRec(cpopup, Color{25,31,27,255});
                    DrawRectangleLinesEx(cpopup, 2, Color{67,78,59,255}); DrawRectangle(int(cpopup.x),int(cpopup.y),int(cpopup.width),3,Color{158,174,113,255});
                    DrawText("CREDITS", (int)cpopup.x + 20, (int)cpopup.y + 15, 22, Color{230,210,100,255});

                    DrawText("Created by: Anh Luan PHAN", (int)cpopup.x + 20, (int)cpopup.y + 60, 18, Color{255,220,90,255});
                    DrawText("Music: Kevin MacLeod (incompetech.com) - CC BY 4.0", (int)cpopup.x + 20, (int)cpopup.y + 90, 15, Color{180,180,180,255});
                    DrawText(TextFormat("Version: %s", GameConstants::GAME_VERSION), (int)cpopup.x + 20, (int)cpopup.y + 115, 15, Color{150,150,150,255});

                    DrawText("Game license: GNU AGPL v3", (int)cpopup.x + 20, (int)cpopup.y + 140, 15, Color{180,180,180,255});
                    const char* repo = "https://github.com/Luanium/ZomChess";
                    Rectangle repoLink = {cpopup.x + 20, cpopup.y + 165, (float)MeasureText(repo, 15), 20};
                    bool repoHover = CheckCollisionPointRec(mouse, repoLink);
                    DrawText(repo, (int)repoLink.x, (int)repoLink.y, 15, repoHover ? WHITE : SKYBLUE);
                    if (mouseClicked && repoHover) {
                        OpenURL(repo);
                        suppressNextClick = true;
                    }

                    Rectangle closeBtn = { cpopup.x + cpopup.width/2 - 80, cpopup.y + cpopup.height - 55, 160, 38 };
                    DrawRectangleRec(closeBtn, Color{34,42,34,255}); DrawRectangleLinesEx(closeBtn,1,Color{67,78,59,255});
                    drawCenteredText("Close", closeBtn, 16, WHITE);
                    if (mouseClicked && CheckCollisionPointRec(mouse, closeBtn)) {
                        showCredits = false;
                        suppressNextClick = true;
                    }
                }

                if(showRecords)renderRecords();
                EndDrawing();
}

#ifndef __EMSCRIPTEN__
void RaylibApp::drawFileBrowser(FileBrowser& fb, const char* title) {
                    if (!fb.is_open) return;
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 150});
                    Rectangle box = { GetScreenWidth()/2.0f - 280, GetScreenHeight()/2.0f - 220, 560, 440 };
                    DrawRectangleRec(box, Color{25,31,27,255});
                    DrawRectangleLinesEx(box,2,Color{67,78,59,255}); DrawRectangle(int(box.x),int(box.y),int(box.width),3,Color{158,174,113,255});
                    DrawText(title, (int)box.x + 15, (int)box.y + 12, 18, Color{230,210,100,255});

                    Rectangle upBtn = { box.x + 15, box.y + 40, 50, 26 };
                    DrawRectangleRec(upBtn, Color{34,42,34,255}); DrawRectangleLinesEx(upBtn,1,Color{67,78,59,255});
                    drawCenteredText("Up", upBtn, 14, WHITE);
                    DrawText(fb.current_dir.c_str(), (int)(box.x + 75), (int)box.y + 46, 13, Color{130,210,255,255});

                    if (!fb.error_msg.empty()) {
                        DrawText(fb.error_msg.c_str(), (int)box.x + 15, (int)box.y + 70, 13, Color{255,90,90,255});
                    }

                    float listY = box.y + 92;
                    float listH = (fb.mode == FileBrowser::Mode::Save) ? 240.0f : 280.0f;
                    Rectangle listBox = { box.x + 15, listY, box.width - 30, listH };
                    DrawRectangleRec(listBox, Color{20,26,22,255});

                    static float browserScroll = 0.0f;
                    if (CheckCollisionPointRec(mouse, listBox)) browserScroll -= GetMouseWheelMove() * 20.0f;
                    float rowH = 22.0f;
                    float contentH = fb.entries.size() * rowH;
                    float maxScroll = std::max(0.0f, contentH - listBox.height);
                    browserScroll = std::max(0.0f, std::min(browserScroll, maxScroll));

                    BeginScissorMode((int)listBox.x, (int)listBox.y, (int)listBox.width, (int)listBox.height);
                    for (size_t i = 0; i < fb.entries.size(); ++i) {
                        float ry = listBox.y + i * rowH - browserScroll;
                        if (ry < listBox.y - rowH || ry > listBox.y + listBox.height) continue;
                        Rectangle rowRect = { listBox.x, ry, listBox.width, rowH };
                        bool hovered = CheckCollisionPointRec(mouse, rowRect);
                        if (hovered) DrawRectangleRec(rowRect, Color{59,69,47,255});
                        std::string label = (fb.entries[i].is_dir ? "[DIR] " : "       ") + fb.entries[i].name;
                        Color col = fb.entries[i].is_dir ? Color{255,210,90,255} : RAYWHITE;
                        DrawText(label.c_str(), (int)listBox.x + 5, (int)ry + 3, 14, col);
                        if (mouseClicked && hovered && CheckCollisionPointRec(mouse,listBox)) {
                            if (fb.entries[i].is_dir) {
                                if (fb.entries[i].name == "..") {
                                    fb.navigate(fs::path(fb.current_dir).parent_path().string());
                                } else {
                                    fb.navigate((fs::path(fb.current_dir) / fb.entries[i].name).string());
                                }
                                browserScroll=0;
                                break;
                            } else {
                                fb.selected_path = (fs::path(fb.current_dir) / fb.entries[i].name).string();
                                strncpy(fb.filename_buf, fb.entries[i].name.c_str(), sizeof(fb.filename_buf) - 1);
                            }
                        }
                    }
                    EndScissorMode();

                    float belowListY = listY + listH + 10;
                    if (fb.mode == FileBrowser::Mode::Save) {
                        DrawText("File name:", (int)box.x + 15, (int)belowListY, 14, RAYWHITE);
                        Rectangle nameBox = { box.x + 110, belowListY - 4, box.width - 125, 26 };
                        DrawRectangleRec(nameBox, Color{20,20,22,255});
                        DrawRectangleLinesEx(nameBox, 1, Color{90,90,90,255});
                        DrawText(fb.filename_buf, (int)nameBox.x + 5, (int)nameBox.y + 5, 14, RAYWHITE);
                        int ch = GetCharPressed();
                        while (ch > 0) {
                            size_t len = strlen(fb.filename_buf);
                            if (ch >= 32 && ch <= 125 && len < sizeof(fb.filename_buf) - 1) {
                                fb.filename_buf[len] = (char)ch;
                                fb.filename_buf[len + 1] = '\0';
                            }
                            ch = GetCharPressed();
                        }
                        if (IsKeyPressed(KEY_BACKSPACE)) {
                            size_t len = strlen(fb.filename_buf);
                            if (len > 0) fb.filename_buf[len - 1] = '\0';
                        }
                    } else if (!fb.selected_path.empty()) {
                        DrawText(("Selected: " + fs::path(fb.selected_path).filename().string()).c_str(),
                                 (int)box.x + 15, (int)belowListY, 14, Color{100,255,140,255});
                    }

                    Rectangle confirmBtn = { box.x + box.width - 260, box.y + box.height - 45, 120, 34 };
                    Rectangle cancelBtn  = { box.x + box.width - 130, box.y + box.height - 45, 120, 34 };
                    bool isSave = (fb.mode == FileBrowser::Mode::Save);
                    DrawRectangleRec(confirmBtn, Color{59,69,47,255});
                    drawCenteredText(isSave ? "Save" : "Open", confirmBtn, 15, WHITE);
                    DrawRectangleRec(cancelBtn, Color{34,42,34,255}); DrawRectangleLinesEx(cancelBtn,1,Color{67,78,59,255});
                    drawCenteredText("Cancel", cancelBtn, 15, WHITE);

                    if (mouseClicked && CheckCollisionPointRec(mouse, upBtn)) {
                        fb.navigate(fs::path(fb.current_dir).parent_path().string());
                    }
                    if (mouseClicked && CheckCollisionPointRec(mouse, cancelBtn)) {
                        fb.is_open = false;
                    }
                    if (mouseClicked && CheckCollisionPointRec(mouse, confirmBtn)) {
                        if (isSave) {
                            std::string fname = fb.filename_buf;
                            if (!fname.empty()) {
                                if (fname.size() < 4 || fname.substr(fname.size() - 4) != ".zom") fname += ".zom";
                                std::string path = (fs::path(fb.current_dir) / fname).string();
                                if(fs::exists(path) && fb.error_msg != "File exists. Press Save again to overwrite: "+path){
                                    fb.selected_path=path;
                                    fb.error_msg="File exists. Press Save again to overwrite: "+path;
                                    return;
                                }
                                bool ok = state.export_challenge_file(path);
                                if(state.current_scene==GameScene::Playing)
                                    state.add_log(ok?"Exported: "+path:"Export failed.",ImVec4(.6f,.9f,1,1));
                                if(!ok){fb.error_msg="Cannot write file.";return;}
                                ioMessage = ok ? ("Exported to " + fname) : "Export failed!";
                                ioMessageTimer = 3.0f;
                                fb.is_open = false;
                            }
                        } else if (!fb.selected_path.empty()) {
                            // Analyse before importing — always show compatibility info
                            GameState::ImportResult analysis = state.analyze_challenge_file(fb.selected_path);
                            if (!analysis.file_opened) {
                                ioMessage = "Import failed: cannot open file.";
                                ioMessageTimer = 3.0f;
                                fb.is_open = false;
                            } else {
                                // Always show the compatibility popup so the player
                                // explicitly confirms before any import takes effect.
                                pendingImportPath = fb.selected_path;
                                pendingImportAnalysis = analysis;
                                importWarnScroll = 0.0f;
                                showImportWarnPopup = true;
                                importWarnJustOpened = true;  // skip this frame's click
                                fb.is_open = false;
                            }
                        }
                    }
                }
#endif

void RaylibApp::beginRecord(bool imported){
 recordSaved=false;newRecord=false;newMedals=0;runTurns=runAir=runMulti=runDamage=0;runLoot={};
 recordMode=imported?6:5;
 if(!imported){
  GameState preset;
  for(int i=0;i<5;++i){preset.apply_quick_difficulty(i);if(records::configKey(preset.active_config)==records::configKey(state.active_config)){recordMode=i;break;}}
 }
 // Only unmodified preset survival runs qualify for the ranked survival table.
 if(survivalMode)recordMode=recordMode<5?7:recordMode==6?9:8;
}
void RaylibApp::saveRecord(bool survivalFinished){
 if(recordSaved||training.active)return;
 recordSaved=true;
 records::Run r;
 r.date=std::time(nullptr);r.mode=recordMode;r.won=state.game_won&&!state.game_over;
 r.kills=waveKills+(survivalFinished?survivalKills:0);
 r.turns=runTurns+std::min(state.current_turn,state.turn_limit);r.hp=std::max(0,state.human.hp);
 r.air=runAir+state.airstrike_calls;r.multi=std::max(runMulti,state.record_multi);
 r.loot=runLoot;r.loot.append(state.record_loot);
 r.damage=runDamage+state.record_damage;r.limit=state.turn_limit;
 r.waves=survivalFinished?survivalWave+r.won:0;
 r.score=survivalFinished?std::max(0,r.kills*100+r.waves*500+r.hp*20-r.air*GameConstants::Weapons::AIRSTRIKE_SCORE_PENALTY):state.achievement_score();
 auto before=archive.medals();
 newRecord=std::none_of(archive.runs.begin(),archive.runs.end(),[&](const auto& old){return old.mode==r.mode&&old.score>=r.score;});
 archive.runs.push_back(r);auto after=archive.medals();
 for(size_t i=0;i<after.size();++i)if(before[i].value<before[i].target&&after[i].value>=after[i].target)++newMedals;
 if(!archive.save()){newRecord=false;newMedals=0;}
}
void RaylibApp::renderRecords(){
 const bool vi=state.use_vietnamese;
 auto tr=[&](const char* en,const char* vn){return vi?vn:en;};
 Color ink{220,222,204,255},olive{158,174,113,255},gold{230,195,100,255},muted{145,153,130,255};
 DrawRectangle(0,0,1400,654,Color{0,0,0,185});
 DrawRectangle(180,28,1040,598,Color{25,31,27,255});DrawRectangleLinesEx({180,28,1040,598},2,olive);
 auto button=[&](Rectangle r,const char* label,bool active=false){
  DrawRectangleRec(r,active?Color{68,82,52,255}:Color{34,42,34,255});DrawRectangleLinesEx(r,1,olive);drawCenteredText(label,r,16,ink);
  return !confirmRecordsReset&&mouseClicked&&CheckCollisionPointRec(mouse,r);
 };
 DrawText(tr("SURVIVOR RECORDS","HỒ SƠ SINH TỒN"),204,44,26,olive);
 if(button({1090,42,108,32},tr("Close","Đóng"))){showRecords=false;suppressNextClick=true;return;}
 if(button({880,42,198,32},tr("Reset all records","Xóa toàn bộ hồ sơ"))){confirmRecordsReset=true;mouseClicked=false;}
 long long kills=0,wins=0;for(const auto& r:archive.runs){kills+=r.kills;wins+=r.won;}
 DrawText(TextFormat("%s: %d   %s: %lld   %s: %lld",tr("Runs","Số trận"),int(archive.runs.size()),tr("Wins","Thắng"),wins,tr("Eliminated","Đã hạ"),kills),204,84,18,ink);
 const char* tabs[]={tr("Leaderboard","Xếp hạng"),tr("Achievements","Chiến tích"),tr("History","Lịch sử")};
 for(int i=0;i<3;++i)if(button({204.f+i*220,118,210,34},tabs[i],recordsTab==i)){recordsTab=i;recordsScroll=0;}
 const char* modes[]={tr("Easy","Dễ"),tr("Normal","Thường"),tr("Hard","Khó"),tr("Nightmare","Ác mộng"),tr("Unfair","Bất công"),tr("Custom","Tùy chỉnh"),tr("Imported","Nhập"),tr("Survival","Sinh tồn"),tr("Custom survival","Sinh tồn tùy chỉnh"),tr("Imported survival","Sinh tồn nhập")};
 if(recordsTab!=1)for(int i=0;i<10;++i)if(button({204.f+(i%5)*198,164.f+(i/5)*32,192,30},modes[i],recordsFilter==i)){recordsFilter=i;recordsScroll=0;}
 int top=recordsTab==1?168:234;
 int maxRows=recordsTab==1?5:10;
 auto medals=archive.medals();std::vector<records::Run> rows;
 for(const auto& r:archive.runs)if(r.mode==recordsFilter)rows.push_back(r);
 if(recordsTab==0)std::stable_sort(rows.begin(),rows.end(),[](const auto& a,const auto& b){return a.score>b.score;});else std::reverse(rows.begin(),rows.end());
 int count=recordsTab==1?int(medals.size()):int(rows.size());
 recordsScroll=std::clamp(recordsScroll-(confirmRecordsReset?0:int(GetMouseWheelMove())),0,std::max(0,count-maxRows));
 if(recordsTab==1){
  int unlocked=0;for(auto m:medals)unlocked+=m.value>=m.target;
  DrawText(TextFormat("%d / %d",unlocked,int(medals.size())),1050,124,18,gold);
  for(int i=recordsScroll;i<std::min(count,recordsScroll+maxRows);++i){
   auto m=medals[i];float y=top+(i-recordsScroll)*80;bool done=m.value>=m.target;
   DrawRectangle(204,y,992,73,Color{34,42,34,255});
   DrawText(vi?m.vi:m.en,218,y+7,18,done?gold:ink);
   DrawText(vi?m.descVi:m.desc,218,y+32,15,muted);
   float pct=float(std::min(m.value,m.target))/m.target;
   DrawRectangle(770,y+24,300,14,Color{14,19,15,255});DrawRectangle(770,y+24,300*pct,14,done?gold:olive);
   DrawText(TextFormat("%lld/%lld  %d%%",std::min(m.value,m.target),m.target,int(pct*100)),770,y+44,15,ink);
   DrawText(done?tr("UNLOCKED","ĐÃ MỞ"):tr("LOCKED","CHƯA MỞ"),1080,y+22,13,done?gold:muted);
  }
 }else{
  DrawText(tr("Rank / Date             Score        Kills        Turns        HP        Waves       Result","Hạng / Ngày             Điểm         Đã hạ       Lượt         HP        Đợt         Kết quả"),210,top,16,olive);
  if(rows.empty())DrawText(tr("No records yet.","Chưa có thành tích."),210,top+45,20,muted);
  for(int i=recordsScroll;i<std::min(count,recordsScroll+maxRows);++i){
   auto r=rows[i];int y=top+28+(i-recordsScroll)*32;
   std::time_t date=r.date;char stamp[24]="";if(auto t=std::localtime(&date))std::strftime(stamp,sizeof stamp,"%Y-%m-%d",t);
   DrawRectangle(204,y,992,29,Color{34,42,34,255});
   DrawText(TextFormat("#%d  %s",i+1,stamp),210,y+5,15,ink);
   DrawText(TextFormat("%d",r.score),445,y+5,15,gold);DrawText(TextFormat("%d",r.kills),570,y+5,15,ink);
   DrawText(TextFormat("%d",r.turns),685,y+5,15,ink);DrawText(TextFormat("%d",r.hp),800,y+5,15,ink);DrawText(TextFormat("%d",r.waves),890,y+5,15,ink);
   DrawText(r.won?tr("Win","Thắng"):tr("Loss","Thua"),1030,y+5,15,r.won?olive:Color{210,110,90,255});
  }
 }
 if(archive.error)DrawText(tr("Records storage unavailable.","Không thể lưu hồ sơ."),204,590,16,RED);
 else DrawText(tr("Scroll to browse. Records are saved automatically.","Cuộn để xem. Hồ sơ được lưu tự động."),204,590,15,muted);
 if(confirmRecordsReset){
  DrawRectangle(0,0,1400,654,Color{0,0,0,195});
  Rectangle panel{390,210,620,234};
  DrawRectangleRec(panel,Color{32,37,30,255});DrawRectangleLinesEx(panel,2,Color{180,85,65,255});
  drawCenteredText(tr("RESET ALL RECORDS?","XÓA TOÀN BỘ HỒ SƠ?"),{410,225,580,40},24,ink);
  drawCenteredText(tr("All scores, match history and achievements will be erased.","Mọi điểm số, lịch sử trận và chiến tích sẽ bị xóa."),{410,276,580,28},18,ink);
  drawCenteredText(tr("This cannot be undone.","Không thể hoàn tác thao tác này."),{410,309,580,28},18,gold);
  Rectangle cancel{420,365,260,48},erase{720,365,260,48};
  DrawRectangleRec(cancel,Color{58,70,48,255});DrawRectangleRec(erase,Color{125,48,39,255});
  drawCenteredText(tr("Cancel","Hủy"),cancel,18,ink);
  drawCenteredText(tr("Erase and reset","Xóa và đặt lại"),erase,18,ink);
  if(mouseClicked&&CheckCollisionPointRec(mouse,cancel)){confirmRecordsReset=false;mouseClicked=false;}
  else if(mouseClicked&&CheckCollisionPointRec(mouse,erase)){
   if(archive.reset()){recordsScroll=0;newRecord=false;newMedals=0;}
   confirmRecordsReset=false;mouseClicked=false;
  }
 }

}
