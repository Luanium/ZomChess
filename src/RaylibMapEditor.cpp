#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <sstream>

void RaylibApp::mapEditor() {
                int mw = state.active_config.map_width;
                int mh = state.active_config.map_height;

                static int editorViewX = 0;
                static int editorViewY = 0;
                int editorMaxViewX = std::max(0, mw - VIEW_CELLS);
                int editorMaxViewY = std::max(0, mh - VIEW_CELLS);
                editorViewX = std::max(0, std::min(editorViewX, editorMaxViewX));
                editorViewY = std::max(0, std::min(editorViewY, editorMaxViewY));

                float scrollThicknessEditor = 12.0f;
                float colTerrainX = boardOffset + VIEW_CELLS * cellSize + 6.0f + scrollThicknessEditor + 24.0f;
                float colZombieX  = colTerrainX + 210;
                float colHumanX   = colZombieX + 210;

                auto resizeCustomMap = [&](int newW, int newH) {
                    newW = std::max(1, newW);
                    newH = std::max(1, newH);
                    auto oldGrid = state.active_config.custom_grid;
                    int oldW = (int)oldGrid.size();
                    int oldH = oldGrid.empty() ? 0 : (int)oldGrid[0].size();

                    std::vector<std::vector<Terrain>> newGrid(newW, std::vector<Terrain>(newH, Terrain::Dirt));
                    for (int x = 0; x < std::min(oldW, newW); ++x)
                        for (int y = 0; y < std::min(oldH, newH); ++y)
                            newGrid[x][y] = oldGrid[x][y];
                    state.active_config.custom_grid = newGrid;
                    state.active_config.map_width = newW;
                    state.active_config.map_height = newH;

                    auto& spawns = state.active_config.custom_zombie_spawns;
                    spawns.erase(std::remove_if(spawns.begin(), spawns.end(),
                        [&](const ZombieSpawn& zs) { return zs.pos.x >= newW || zs.pos.y >= newH; }),
                        spawns.end());

                    if (state.active_config.custom_human_pos_set &&
                        (state.active_config.custom_human_pos.x >= newW || state.active_config.custom_human_pos.y >= newH)) {
                        state.active_config.custom_human_pos_set = false;
                    }

                    editorViewX = std::max(0, std::min(editorViewX, std::max(0, newW - VIEW_CELLS)));
                    editorViewY = std::max(0, std::min(editorViewY, std::max(0, newH - VIEW_CELLS)));
                };

                Rectangle mapWField    = { colTerrainX, 40, 150, 30 };
                Rectangle mapWMinus    = { colTerrainX + 155, 40, 26, 30 };
                Rectangle mapWPlus     = { colTerrainX + 185, 40, 26, 30 };
                Rectangle mapHField    = { colZombieX, 40, 150, 30 };
                Rectangle mapHMinus    = { colZombieX + 155, 40, 26, 30 };
                Rectangle mapHPlus     = { colZombieX + 185, 40, 26, 30 };

                const float btnH = 36.0f;
                const float btnStep = 40.0f;
                const float btnStartY = 130.0f;

                Rectangle brushDirt   = { colTerrainX, btnStartY + 0*btnStep, 200, btnH };
                Rectangle brushWall   = { colTerrainX, btnStartY + 1*btnStep, 200, btnH };
                Rectangle brushWater  = { colTerrainX, btnStartY + 2*btnStep, 200, btnH };
                Rectangle brushForest = { colTerrainX, btnStartY + 3*btnStep, 200, btnH };
                Rectangle brushIce    = { colTerrainX, btnStartY + 4*btnStep, 200, btnH };
                Rectangle brushResetTerrain = { colTerrainX, btnStartY + 5*btnStep, 200, btnH };

                Rectangle brushZClever   = { colZombieX, btnStartY + 0*btnStep, 200, btnH };
                Rectangle brushZFast     = { colZombieX, btnStartY + 1*btnStep, 200, btnH };
                Rectangle brushZExplode  = { colZombieX, btnStartY + 2*btnStep, 200, btnH };
                Rectangle brushZVampire  = { colZombieX, btnStartY + 3*btnStep, 200, btnH };
                Rectangle brushZSick     = { colZombieX, btnStartY + 4*btnStep, 200, btnH };
                Rectangle brushZCorruptor = { colZombieX, btnStartY + 5*btnStep, 200, btnH };
                Rectangle brushZErase    = { colZombieX, btnStartY + 6*btnStep, 200, btnH };
                Rectangle brushZEraseAll = { colZombieX, btnStartY + 7*btnStep, 200, btnH };

                Rectangle brushHuman       = { colHumanX, btnStartY + 0*btnStep, 200, btnH };
                Rectangle brushHumanUnset  = { colHumanX, btnStartY + 1*btnStep, 200, btnH };

                float belowColumnsY = btnStartY + 8 * btnStep + 60.0f;
                Rectangle resetMapBtn    = { colTerrainX, belowColumnsY,        260, 44 };
                Rectangle saveReturnBtn  = { colTerrainX, belowColumnsY + 60.0f, 260, 44 };

                bool anyPopupOpen = showConfirmEraseAllZombies || showConfirmResetMap || showConfirmResetTerrain;
                if (mouseClicked && !anyPopupOpen) {
                    if (CheckCollisionPointRec(mouse, mapWMinus)) resizeCustomMap(mw - 1, mh);
                    if (CheckCollisionPointRec(mouse, mapWPlus))  resizeCustomMap(mw + 1, mh);
                    if (CheckCollisionPointRec(mouse, mapHMinus)) resizeCustomMap(mw, mh - 1);
                    if (CheckCollisionPointRec(mouse, mapHPlus))  resizeCustomMap(mw, mh + 1);

                    if (CheckCollisionPointRec(mouse, brushDirt))   { editorSelectedTerrain = Terrain::Dirt;   editorPlacingZombie = false; editorPlacingHuman = false; }
                    if (CheckCollisionPointRec(mouse, brushWall))   { editorSelectedTerrain = Terrain::Wall;   editorPlacingZombie = false; editorPlacingHuman = false; }
                    if (CheckCollisionPointRec(mouse, brushWater))  { editorSelectedTerrain = Terrain::Water;  editorPlacingZombie = false; editorPlacingHuman = false; }
                    if (CheckCollisionPointRec(mouse, brushForest)) { editorSelectedTerrain = Terrain::Forest; editorPlacingZombie = false; editorPlacingHuman = false; }
                    if (CheckCollisionPointRec(mouse, brushIce))    { editorSelectedTerrain = Terrain::Ice;    editorPlacingZombie = false; editorPlacingHuman = false; }
                    if (CheckCollisionPointRec(mouse, brushResetTerrain)) {
                        showConfirmResetTerrain = true;
                        resetTerrainJustOpened = true;
                    }

                    if (CheckCollisionPointRec(mouse, brushZClever))   { editorPlacingZombie = true; editorPlacingHuman = false; editorEraseZombieMode = false; editorSelectedZombieType = ZombieType::Clever; }
                    if (CheckCollisionPointRec(mouse, brushZFast))      { editorPlacingZombie = true; editorPlacingHuman = false; editorEraseZombieMode = false; editorSelectedZombieType = ZombieType::Fast; }
                    if (CheckCollisionPointRec(mouse, brushZExplode))   { editorPlacingZombie = true; editorPlacingHuman = false; editorEraseZombieMode = false; editorSelectedZombieType = ZombieType::Exploding; }
                    if (CheckCollisionPointRec(mouse, brushZVampire))   { editorPlacingZombie = true; editorPlacingHuman = false; editorEraseZombieMode = false; editorSelectedZombieType = ZombieType::Vampire; }
                    if (CheckCollisionPointRec(mouse, brushZSick))      { editorPlacingZombie = true; editorPlacingHuman = false; editorEraseZombieMode = false; editorSelectedZombieType = ZombieType::Sick; }
                    if (CheckCollisionPointRec(mouse, brushZCorruptor)) { editorPlacingZombie = true; editorPlacingHuman = false; editorEraseZombieMode = false; editorSelectedZombieType = ZombieType::Corruptor; }
                    if (CheckCollisionPointRec(mouse, brushZErase))     { editorPlacingZombie = true; editorPlacingHuman = false; editorEraseZombieMode = true; }

                    if (CheckCollisionPointRec(mouse, brushHuman))    { editorPlacingHuman = true; editorPlacingZombie = false; }
                    if (CheckCollisionPointRec(mouse, brushHumanUnset)) {
                        state.active_config.custom_human_pos_set = false;
                        editorPlacingHuman = false;
                    }
                    if (CheckCollisionPointRec(mouse, brushZEraseAll)) {
                        showConfirmEraseAllZombies = true;
                        eraseAllZombiesJustOpened = true;
                    }

                    if (CheckCollisionPointRec(mouse, resetMapBtn)) {
                        showConfirmResetMap = true;
                        resetMapJustOpened = true;
                    }

                    if (CheckCollisionPointRec(mouse, saveReturnBtn)) {
                        if (!state.active_config.custom_zombie_spawns.empty()) {
                            int cClever = 0, cFast = 0, cExplode = 0, cVampire = 0, cSick = 0, cCorruptor = 0;
                            for (const auto& zs : state.active_config.custom_zombie_spawns) {
                                switch (zs.type) {
                                    case ZombieType::Clever:    cClever++; break;
                                    case ZombieType::Fast:      cFast++; break;
                                    case ZombieType::Exploding: cExplode++; break;
                                    case ZombieType::Vampire:   cVampire++; break;
                                    case ZombieType::Sick:      cSick++; break;
                                    case ZombieType::Corruptor: cCorruptor++; break;
                                }
                            }
                            state.active_config.count_normal     = cClever;
                            state.active_config.count_fast       = cFast;
                            state.active_config.count_exploding  = cExplode;
                            state.active_config.count_vampire    = cVampire;
                            state.active_config.count_sick       = cSick;
                            state.active_config.count_corruptor  = cCorruptor;
                        }
                        state.current_scene = GameScene::MainMenu;
                    }
                }
                // Human placement: only on click, never on Wall tiles
                if (editorPlacingHuman && mouseClicked && !anyPopupOpen) {
                    int lx = (int)((mouse.x - boardOffset) / cellSize);
                    int ly = (int)((mouse.y - boardOffset) / cellSize);
                    int tx = editorViewX + lx;
                    int ty = editorViewY + ly;
                    if (lx >= 0 && lx < VIEW_CELLS && ly >= 0 && ly < VIEW_CELLS &&
                        tx >= 0 && tx < mw && ty >= 0 && ty < mh &&
                        state.active_config.custom_grid[tx][ty] != Terrain::Wall) {
                        state.active_config.custom_human_pos = {tx, ty};
                        state.active_config.custom_human_pos_set = true;
                    }
                }

                // Zombie placement: only on click (not held), and never on Wall tiles
                if (editorPlacingZombie && mouseClicked && !anyPopupOpen) {
                    int lx = (int)((mouse.x - boardOffset) / cellSize);
                    int ly = (int)((mouse.y - boardOffset) / cellSize);
                    int tx = editorViewX + lx;
                    int ty = editorViewY + ly;
                    if (lx >= 0 && lx < VIEW_CELLS && ly >= 0 && ly < VIEW_CELLS &&
                        tx >= 0 && tx < mw && ty >= 0 && ty < mh) {
                        auto& spawns = state.active_config.custom_zombie_spawns;
                        spawns.erase(std::remove_if(spawns.begin(), spawns.end(),
                            [&](const ZombieSpawn& zs) { return zs.pos.x == tx && zs.pos.y == ty; }),
                            spawns.end());
                        if (!editorEraseZombieMode && state.active_config.custom_grid[tx][ty] != Terrain::Wall) {
                            spawns.push_back({Position{tx, ty}, editorSelectedZombieType});
                        }
                    }
                }

                // Terrain painting: held drag, like before
                if (!editorPlacingZombie && !editorPlacingHuman && !anyPopupOpen && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                    int lx = (int)((mouse.x - boardOffset) / cellSize);
                    int ly = (int)((mouse.y - boardOffset) / cellSize);
                    int tx = editorViewX + lx;
                    int ty = editorViewY + ly;
                    if (lx >= 0 && lx < VIEW_CELLS && ly >= 0 && ly < VIEW_CELLS &&
                        tx >= 0 && tx < mw && ty >= 0 && ty < mh) {
                        if (state.active_config.custom_human_pos.x == tx && state.active_config.custom_human_pos.y == ty &&
                            editorSelectedTerrain == Terrain::Wall) {
                            // Prevent placing Wall directly on Human's spawn tile
                        } else {
                            state.active_config.custom_grid[tx][ty] = editorSelectedTerrain;
                        }
                    }
                }

                BeginDrawing();
                ClearBackground(Color{22, 23, 25, 255});

                for (int lx = 0; lx < VIEW_CELLS; ++lx) {
                    for (int ly = 0; ly < VIEW_CELLS; ++ly) {
                        int x = editorViewX + lx;
                        int y = editorViewY + ly;
                        if (x >= mw || y >= mh) continue;
                        boardArt.tile(state.active_config.custom_grid[x][y],{lx*cellSize+boardOffset,ly*cellSize+boardOffset,cellSize-2,cellSize-2},x,y,GetTime());
                        if (state.active_config.custom_human_pos_set &&
                            x == state.active_config.custom_human_pos.x && y == state.active_config.custom_human_pos.y) {
                            boardArt.actor(art::Sprite::Human,{lx*cellSize+boardOffset+3,ly*cellSize+boardOffset+3,cellSize-6,cellSize-6},GetTime(),0,false,false,false,false);
                            boardArt.corners({lx*cellSize+boardOffset+1,ly*cellSize+boardOffset+1,cellSize-4,cellSize-4},boardArt.palette().accent);
                        }
                    }
                }

                // Coordinate labels
                for (int lx = 0; lx < VIEW_CELLS; ++lx) {
                    int mapX = editorViewX + lx;
                    if (mapX >= mw) continue;
                    DrawText(TextFormat("%d", mapX + 1), (int)(lx * cellSize + boardOffset + cellSize * 0.35f), (int)(boardOffset - 16), 12, Color{180,190,205,255});
                }
                for (int ly = 0; ly < VIEW_CELLS; ++ly) {
                    int mapY = editorViewY + ly;
                    if (mapY >= mh) continue;
                    DrawText(TextFormat("%d", mapY + 1), (int)(boardOffset - 16), (int)(ly * cellSize + boardOffset + cellSize * 0.28f), 12, Color{180,190,205,255});
                }

                for (const auto& zs : state.active_config.custom_zombie_spawns) {
                    int zlx = zs.pos.x - editorViewX;
                    int zly = zs.pos.y - editorViewY;
                    if (zlx < 0 || zlx >= VIEW_CELLS || zly < 0 || zly >= VIEW_CELLS) continue;
                    float zx = zlx * cellSize + boardOffset + 3.0f;
                    float zy = zly * cellSize + boardOffset + 3.0f;
                    boardArt.actor(art::zombie(zs.type),{zx,zy,cellSize-6,cellSize-6},GetTime(),art::visualHash(zs.pos.x,zs.pos.y),false,false,false,false);
                }

                // ── Horizontal scrollbar ──
                {
                    static bool ehDragging = false;
                    static float ehDragStartMouseX = 0.0f;
                    static float ehDragStartPct = 0.0f;

                    float trackW = VIEW_CELLS * cellSize;
                    Rectangle hTrack = { boardOffset, boardOffset + VIEW_CELLS * cellSize + 6, trackW, scrollThicknessEditor };
                    DrawRectangleRounded(hTrack, 0.5f, 4, Color{40,40,40,255});
                    if (editorMaxViewX > 0) {
                        float thumbW = std::max(30.0f, (float)VIEW_CELLS / mw * trackW);
                        float curPct = (float)editorViewX / editorMaxViewX;
                        float thumbX = hTrack.x + curPct * (trackW - thumbW);
                        Rectangle hThumb = { thumbX, hTrack.y, thumbW, scrollThicknessEditor };
                        bool hHover = CheckCollisionPointRec(mouse, hThumb);
                        DrawRectangleRounded(hThumb, 0.5f, 4, hHover ? Color{170,170,170,255} : Color{110,110,110,255});

                        if (mouseDown) {
                            if (!ehDragging && CheckCollisionPointRec(mouse, hThumb)) {
                                ehDragging = true;
                                ehDragStartMouseX = mouse.x;
                                ehDragStartPct = curPct;
                            }
                            if (ehDragging) {
                                float deltaPx = mouse.x - ehDragStartMouseX;
                                float deltaPct = deltaPx / (trackW - thumbW);
                                float newPct = std::max(0.0f, std::min(1.0f, ehDragStartPct + deltaPct));
                                editorViewX = (int)std::round(newPct * editorMaxViewX);
                            }
                        } else {
                            ehDragging = false;
                        }
                    }
                }

                // ── Vertical scrollbar ──
                {
                    static bool evDragging = false;
                    static float evDragStartMouseY = 0.0f;
                    static float evDragStartPct = 0.0f;

                    float trackH = VIEW_CELLS * cellSize;
                    Rectangle vTrack = { boardOffset + VIEW_CELLS * cellSize + 6, boardOffset, scrollThicknessEditor, trackH };
                    DrawRectangleRounded(vTrack, 0.5f, 4, Color{40,40,40,255});
                    if (editorMaxViewY > 0) {
                        float thumbH = std::max(30.0f, (float)VIEW_CELLS / mh * trackH);
                        float curPct = (float)editorViewY / editorMaxViewY;
                        float thumbY = vTrack.y + curPct * (trackH - thumbH);
                        Rectangle vThumb = { vTrack.x, thumbY, scrollThicknessEditor, thumbH };
                        bool vHover = CheckCollisionPointRec(mouse, vThumb);
                        DrawRectangleRounded(vThumb, 0.5f, 4, vHover ? Color{170,170,170,255} : Color{110,110,110,255});

                        if (mouseDown) {
                            if (!evDragging && CheckCollisionPointRec(mouse, vThumb)) {
                                evDragging = true;
                                evDragStartMouseY = mouse.y;
                                evDragStartPct = curPct;
                            }
                            if (evDragging) {
                                float deltaPx = mouse.y - evDragStartMouseY;
                                float deltaPct = deltaPx / (trackH - thumbH);
                                float newPct = std::max(0.0f, std::min(1.0f, evDragStartPct + deltaPct));
                                editorViewY = (int)std::round(newPct * editorMaxViewY);
                            }
                        } else {
                            evDragging = false;
                        }
                    }
                }

                // ── Map size row ──
                // ── Map size row ──
                DrawText("Map Size:", (int)colTerrainX, 15, 18, Color{255, 140, 220, 255});

                DrawRectangleRec(mapWField, Color{35,35,38,255});
                drawCenteredText(TextFormat("Width: %d", mw), mapWField, 15, WHITE);
                DrawRectangleRec(mapWMinus, DARKGRAY);
                drawCenteredText("-", mapWMinus, 16, WHITE);
                DrawRectangleRec(mapWPlus, DARKGRAY);
                drawCenteredText("+", mapWPlus, 16, WHITE);

                DrawRectangleRec(mapHField, Color{35,35,38,255});
                drawCenteredText(TextFormat("Height: %d", mh), mapHField, 15, WHITE);
                DrawRectangleRec(mapHMinus, DARKGRAY);
                drawCenteredText("-", mapHMinus, 16, WHITE);
                DrawRectangleRec(mapHPlus, DARKGRAY);
                drawCenteredText("+", mapHPlus, 16, WHITE);

                DrawText("Shrinking removes terrain/zombies outside new bounds; Human position may unset.",
                         (int)mapWField.x, (int)(mapWField.y + mapWField.height + 6), 12, Color{255,200,80,255});

                // ── Column 1: Terrain ──
                DrawText("Terrain:", (int)brushDirt.x, btnStartY - 24.0f, 18, Color{255, 140, 220, 255});
                DrawRectangleRec(brushDirt, (!editorPlacingZombie && !editorPlacingHuman && editorSelectedTerrain == Terrain::Dirt) ? Color{160,90,40,255} : DARKGRAY);
                drawCenteredText("Dirt", brushDirt, 16, WHITE);
                boardArt.draw(art::Sprite::Dirt,{brushDirt.x+6,brushDirt.y+4,28,28});
                DrawRectangleRec(brushWall, (!editorPlacingZombie && !editorPlacingHuman && editorSelectedTerrain == Terrain::Wall) ? Color{110,110,120,255} : DARKGRAY);
                drawCenteredText("Wall", brushWall, 16, WHITE);
                boardArt.draw(art::Sprite::Wall,{brushWall.x+6,brushWall.y+4,28,28});
                DrawRectangleRec(brushWater, (!editorPlacingZombie && !editorPlacingHuman && editorSelectedTerrain == Terrain::Water) ? Color{60,120,180,255} : DARKGRAY);
                drawCenteredText("Water", brushWater, 16, WHITE);
                boardArt.draw(art::Sprite::Water,{brushWater.x+6,brushWater.y+4,28,28});
                DrawRectangleRec(brushForest, (!editorPlacingZombie && !editorPlacingHuman && editorSelectedTerrain == Terrain::Forest) ? Color{50,150,60,255} : DARKGRAY);
                drawCenteredText("Forest", brushForest, 16, WHITE);
                boardArt.draw(art::Sprite::Forest,{brushForest.x+6,brushForest.y+4,28,28});
                DrawRectangleRec(brushIce, (!editorPlacingZombie && !editorPlacingHuman && editorSelectedTerrain == Terrain::Ice) ? Color{140,200,240,255} : DARKGRAY);
                drawCenteredText("Ice", brushIce, 16, WHITE);
                boardArt.draw(art::Sprite::Ice,{brushIce.x+6,brushIce.y+4,28,28});
                auto terrainNameStr = [](Terrain t) -> const char* {
                    switch (t) {
                        case Terrain::Dirt:   return "Dirt";
                        case Terrain::Wall:   return "Wall";
                        case Terrain::Water:  return "Water";
                        case Terrain::Forest: return "Forest";
                        case Terrain::Ice:    return "Ice";
                        default: return "?";
                    }
                };
                DrawRectangleRec(brushResetTerrain, Color{140,20,20,255});
                drawCenteredText(TextFormat("Fill All: %s", terrainNameStr(editorSelectedTerrain)), brushResetTerrain, 14, WHITE);

                // ── Column 2: Zombies ──
                DrawText("Zombies:", (int)brushZClever.x, btnStartY - 24.0f, 18, Color{255, 140, 220, 255});
                auto zBrushColor = [&](ZombieType t, bool erase) -> Color {
                    if (editorPlacingZombie && ((erase && editorEraseZombieMode) || (!erase && !editorEraseZombieMode && editorSelectedZombieType == t)))
                        return Color{200, 60, 60, 255};
                    return DARKGRAY;
                };
                DrawRectangleRec(brushZClever, zBrushColor(ZombieType::Clever, false));
                drawCenteredText("Clever", brushZClever, 15, Color{45,175,90,255});
                boardArt.draw(art::Sprite::Clever,{brushZClever.x+6,brushZClever.y+4,28,28});
                DrawRectangleRec(brushZFast, zBrushColor(ZombieType::Fast, false));
                drawCenteredText("Fast", brushZFast, 15, Color{55,168,255,255});
                boardArt.draw(art::Sprite::Fast,{brushZFast.x+6,brushZFast.y+4,28,28});
                DrawRectangleRec(brushZExplode, zBrushColor(ZombieType::Exploding, false));
                drawCenteredText("Exploding", brushZExplode, 15, Color{220,110,15,255});
                boardArt.draw(art::Sprite::Exploder,{brushZExplode.x+6,brushZExplode.y+4,28,28});
                DrawRectangleRec(brushZVampire, zBrushColor(ZombieType::Vampire, false));
                drawCenteredText("Vampire", brushZVampire, 15, Color{130,30,130,255});
                boardArt.draw(art::Sprite::Vampire,{brushZVampire.x+6,brushZVampire.y+4,28,28});
                DrawRectangleRec(brushZSick, zBrushColor(ZombieType::Sick, false));
                drawCenteredText("Sick", brushZSick, 15, Color{210,190,65,255});
                boardArt.draw(art::Sprite::Sick,{brushZSick.x+6,brushZSick.y+4,28,28});
                DrawRectangleRec(brushZCorruptor, zBrushColor(ZombieType::Corruptor, false));
                drawCenteredText("Corruptor", brushZCorruptor, 15, Color{0,210,190,255});
                boardArt.draw(art::Sprite::Corruptor,{brushZCorruptor.x+6,brushZCorruptor.y+4,28,28});
                DrawRectangleRec(brushZErase, (editorPlacingZombie && editorEraseZombieMode) ? Color{200,60,60,255} : DARKGRAY);
                drawCenteredText("Erase Zombie", brushZErase, 15, WHITE);
                DrawRectangleRec(brushZEraseAll, Color{140,20,20,255});
                drawCenteredText("Erase All Zombies", brushZEraseAll, 15, WHITE);
                if (state.active_config.custom_zombie_spawns.empty()) {
                    DrawText("(random spawn)", (int)brushZClever.x, (int)(brushZEraseAll.y + brushZEraseAll.height + 8), 13, LIGHTGRAY);
                }

                // ── Column 3: Human ──
                DrawText("Human:", (int)brushHuman.x, btnStartY - 24.0f, 18, Color{255, 140, 220, 255});
                DrawRectangleRec(brushHuman, editorPlacingHuman ? Color{200,60,60,255} : DARKGRAY);
                drawCenteredText("Place Human", brushHuman, 15, WHITE);
                boardArt.draw(art::Sprite::Human,{brushHuman.x+6,brushHuman.y+4,28,28});
                DrawRectangleRec(brushHumanUnset, DARKGRAY);
                drawCenteredText("Unset Position", brushHumanUnset, 15, WHITE);
                if (!state.active_config.custom_human_pos_set) {
                    DrawText("(random spawn)", (int)brushHuman.x, (int)(brushHumanUnset.y + brushHumanUnset.height + 8), 13, LIGHTGRAY);
                }

                DrawRectangleRec(saveReturnBtn, Color{15,110,15,255});
                drawCenteredText("Save & Return", saveReturnBtn, 16, WHITE);
                DrawRectangleRec(resetMapBtn, Color{140,20,20,255});
                drawCenteredText("Reset to Empty Map", resetMapBtn, 16, WHITE);

                if (showConfirmEraseAllZombies) {
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 150});
                    Rectangle popup = { GetScreenWidth()/2.0f - 220, GetScreenHeight()/2.0f - 80, 440, 160 };
                    DrawRectangleRec(popup, Color{25,31,27,255});
                    DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});
                    DrawText("Erase ALL placed zombies from this map?", (int)popup.x + 20, (int)popup.y + 25, 16, RAYWHITE);
                    DrawText("This cannot be undone.", (int)popup.x + 20, (int)popup.y + 50, 14, Color{255,200,80,255});

                    Rectangle yesBtn = { popup.x + 40,  popup.y + 100, 170, 40 };
                    Rectangle noBtn  = { popup.x + 230, popup.y + 100, 170, 40 };
                    DrawRectangleRec(yesBtn, Color{34,42,34,255}); DrawRectangleLinesEx(yesBtn,1,Color{67,78,59,255});
                    drawCenteredText("Yes, Erase All", yesBtn, 15, WHITE);
                    DrawRectangleRec(noBtn, Color{34,42,34,255}); DrawRectangleLinesEx(noBtn,1,Color{67,78,59,255});
                    drawCenteredText("Cancel", noBtn, 15, WHITE);

                    if (mouseClicked && !eraseAllZombiesJustOpened && CheckCollisionPointRec(mouse, yesBtn)) {
                        state.active_config.custom_zombie_spawns.clear();
                        showConfirmEraseAllZombies = false;
                    } else if (mouseClicked && !eraseAllZombiesJustOpened && CheckCollisionPointRec(mouse, noBtn)) {
                        showConfirmEraseAllZombies = false;
                    }
                    eraseAllZombiesJustOpened = false;
                }

                if (showConfirmResetMap) {
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 150});
                    Rectangle popup = { GetScreenWidth()/2.0f - 220, GetScreenHeight()/2.0f - 80, 440, 160 };
                    DrawRectangleRec(popup, Color{25,31,27,255});
                    DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});
                    DrawText("Reset map to empty?", (int)popup.x + 20, (int)popup.y + 22, 16, RAYWHITE);
                    DrawText("(All Dirt, no zombies, no Human)", (int)popup.x + 20, (int)popup.y + 44, 13, Color{200,200,200,255});
                    DrawText("This cannot be undone.", (int)popup.x + 20, (int)popup.y + 68, 14, Color{255,200,80,255});

                    Rectangle yesBtn = { popup.x + 40,  popup.y + 100, 170, 40 };
                    Rectangle noBtn  = { popup.x + 230, popup.y + 100, 170, 40 };
                    DrawRectangleRec(yesBtn, Color{34,42,34,255}); DrawRectangleLinesEx(yesBtn,1,Color{67,78,59,255});
                    drawCenteredText("Yes, Reset", yesBtn, 15, WHITE);
                    DrawRectangleRec(noBtn, Color{34,42,34,255}); DrawRectangleLinesEx(noBtn,1,Color{67,78,59,255});
                    drawCenteredText("Cancel", noBtn, 15, WHITE);

                    if (mouseClicked && !resetMapJustOpened && CheckCollisionPointRec(mouse, yesBtn)) {
                        state.active_config.custom_grid.assign(mw, std::vector<Terrain>(mh, Terrain::Dirt));
                        state.active_config.custom_zombie_spawns.clear();
                        state.active_config.custom_human_pos_set = false;
                        showConfirmResetMap = false;
                    } else if (mouseClicked && !resetMapJustOpened && CheckCollisionPointRec(mouse, noBtn)) {
                        showConfirmResetMap = false;
                    }
                    resetMapJustOpened = false;
                }

                if (showConfirmResetTerrain) {
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{0, 0, 0, 150});
                    Rectangle popup = { GetScreenWidth()/2.0f - 220, GetScreenHeight()/2.0f - 80, 440, 160 };
                    DrawRectangleRec(popup, Color{25,31,27,255});
                    DrawRectangleLinesEx(popup, 2, Color{67,78,59,255}); DrawRectangle(int(popup.x),int(popup.y),int(popup.width),3,Color{158,174,113,255});
                    DrawText(TextFormat("Fill ALL terrain with %s?", terrainNameStr(editorSelectedTerrain)),
                             (int)popup.x + 20, (int)popup.y + 22, 16, RAYWHITE);
                    DrawText("Zombies and Human position are kept.", (int)popup.x + 20, (int)popup.y + 44, 13, Color{200,200,200,255});
                    DrawText("This cannot be undone.", (int)popup.x + 20, (int)popup.y + 68, 14, Color{255,200,80,255});

                    Rectangle yesBtn = { popup.x + 40,  popup.y + 100, 170, 40 };
                    Rectangle noBtn  = { popup.x + 230, popup.y + 100, 170, 40 };
                    DrawRectangleRec(yesBtn, Color{34,42,34,255}); DrawRectangleLinesEx(yesBtn,1,Color{67,78,59,255});
                    drawCenteredText("Yes, Fill", yesBtn, 15, WHITE);
                    DrawRectangleRec(noBtn, Color{34,42,34,255}); DrawRectangleLinesEx(noBtn,1,Color{67,78,59,255});
                    drawCenteredText("Cancel", noBtn, 15, WHITE);

                    if (mouseClicked && !resetTerrainJustOpened && CheckCollisionPointRec(mouse, yesBtn)) {
                        state.active_config.custom_grid.assign(mw, std::vector<Terrain>(mh, editorSelectedTerrain));
                        showConfirmResetTerrain = false;
                    } else if (mouseClicked && !resetTerrainJustOpened && CheckCollisionPointRec(mouse, noBtn)) {
                        showConfirmResetTerrain = false;
                    }
                    resetTerrainJustOpened = false;
                }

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

                EndDrawing();
}
