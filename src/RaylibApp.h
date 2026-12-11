#pragma once
#include "RaylibUiSupport.h"
#include "art/BoardArt.h"
#include "Tutorial.h"
#include "SurvivorRecords.h"
#include <string>
#include <vector>

class RaylibApp final {
public:
    RaylibApp();
    void run();
private:
    static Font loadGameFont();
    void frame();
    void drawCenteredText(const char* text, Rectangle box, float fontSize, Color color);
    bool drawCheckbox(Vector2 mouse,bool clicked,float x,float y,bool checked,const char* label,int fontSize=15);
    void DrawText(const char* text, float x, float y, float size, Color color);
    void centerViewOnHuman();
    void mainMenu(float dtSeconds);
    void mapEditor();
    void handlePlayingInput();
    void renderBoard();
    void renderEffects();
    void renderScrollbars();
    void renderPanel();
    void renderOverlays();
    tutorial::Session training;
    void beginTutorial();
    void loadTutorial(tutorial::Lesson lesson);
    void exitTutorial();
    bool handleTutorialInput();
    void renderTutorial();
    void renderTutorialBoard();
    Rectangle tutorialBtn={60,120,260,32};
#ifndef __EMSCRIPTEN__
    static std::string resolveGuidePath();
#else
    void initWebSplash();
    void webSplash(float dtSeconds);
#endif

    Font gameFont;
    art::BoardArt boardArt;
    bool paletteTogglePending=false;
    art::ActorTrack humanArtTrack;
    std::vector<art::ActorTrack> zombieArtTracks;
    unsigned trackedVisualGeneration = static_cast<unsigned>(-1);
    void updateActorArt(double now);
    GameState state;
    records::Archive archive;
    bool confirmRecordsReset=false;
    bool showRecords=false, recordSaved=false, newRecord=false;
    int recordMode=5, recordsTab=0, recordsFilter=0, recordsScroll=0, newMedals=0;
    int runTurns=0,runAir=0,runMulti=0,runDamage=0;
    LootRecord runLoot;
    void beginRecord(bool imported);
    void saveRecord(bool survivalFinished);
    void renderRecords();
    std::vector<int> lootTileCounts;
    bool mouseClicked = false;
    const float cellSize = GameConstants::Presentation::CELL_SIZE;
    const float boardOffset = GameConstants::Presentation::BOARD_OFFSET;
    static constexpr int VIEW_CELLS = GameConstants::Defaults::VIEW_CELLS;
    int viewX = 0, viewY = 0;
    const float scrollThickness = 12.0f;
    const float panelX = boardOffset + VIEW_CELLS * cellSize + 30;

    const float panelW = 720.0f; // wide enough for 3-per-row terrain/status legend
    const float colW = (panelW - 30.0f) / 4.0f; // 4 equal columns for weapon grid
    Rectangle endTurnBtn = { panelX,               boardOffset+112,colW,44 };
    Rectangle guideBtn   = { panelX + colW + 10,    boardOffset+112,colW,44 };
    Rectangle returnHubTopBtn = { panelX + (colW+10)*2, boardOffset+112,colW,44 };

    Rectangle snapshotBtn = {panelX+(colW+10)*3,boardOffset+112,colW,44};
    Rectangle baitBtn = {panelX+(colW+10)*3,boardOffset+190,colW,48};
    Rectangle airstrikeBtn = {panelX+(colW+10)*3,boardOffset+248,colW,48};
    Rectangle reflexBtn = {panelX+(colW+10)*3,boardOffset+306,colW,48};
    Rectangle moveBtn    = { panelX,               boardOffset+190,colW,48 };
    Rectangle knifeBtn   = { panelX + colW + 10,    boardOffset+190,colW,48 };
    Rectangle icePickBtn = { panelX + (colW+10)*2,  boardOffset+190,colW,48 };
    bool showGuide = false;
    bool showHistory=false;
    float historyScroll=0;
    int historyFilter=0;
    int summaryTurn=0, summaryHP=0, summaryKills=0, summaryLoot=0;
    int baselineHP=0, baselineKills=0;
    std::string summaryWeather;
    Rectangle historyBtn={panelX+panelW-160,boardOffset+500,160,36};
    void renderHistory();
    float guideScroll = 0.0f;
    std::vector<GuideSection> guideSections;
    Rectangle pistolBtn  = { panelX,               boardOffset+248,colW,48 };
    Rectangle shotgunBtn = { panelX + colW + 10,    boardOffset+248,colW,48 };
    Rectangle warpBoltBtn = { panelX + (colW+10)*2, boardOffset+248,colW,48 };

    Rectangle grenadeBtn = { panelX,               boardOffset+306,colW,48 };
    Rectangle molotovBtn = { panelX + colW + 10,    boardOffset+306,colW,48 };
    Rectangle mineBtn    = { panelX + (colW+10)*2,  boardOffset+306,colW,48 };

    Rectangle easyBtn   = { 60, 200, 260, 45 };
    Rectangle mediumBtn = { 60, 255, 260, 45 };
    Rectangle hardBtn   = { 60, 310, 260, 45 };
    Rectangle unfairBtn = { 60, 365, 260, 45 };
#ifndef __EMSCRIPTEN__
    Rectangle exportBtn = { 60, 440, 125, 38 };
    Rectangle importBtn = { 195, 440, 125, 38 };
    Rectangle startCustomBtn = { 60, 490, 260, 40 };
#else
    // Same coordinates as native — layout is identical on WASM
    Rectangle exportBtn      = { 60, 440, 125, 38 };
    Rectangle importBtn      = { 195, 440, 125, 38 };
    Rectangle startCustomBtn = { 60, 490, 260, 40 };
#endif
    Rectangle creditsBtn = { 60, 540, 260, 38 };
#ifndef __EMSCRIPTEN__
    Rectangle quitGameBtn = { 60, 588, 260, 40 };
#endif
    bool showCredits = false;
    bool survivalMode  = false;   // survival: carry HP+ammo across waves
    int  survivalWave  = 0;       // waves cleared so far (0 = not started)
    int  survivalKills = 0;       // total zombie kills across all waves
    bool endMusicPlayed   = false;
    float endingElapsed = 0.f;
    int  waveKills        = 0;
    bool waveKillsCounted = false;
    std::string ioMessage;
    float ioMessageTimer = 0.0f;
    bool hasImportedConfig       = false;
    bool showImportWarnPopup     = false;
    bool importWarnJustOpened    = false;
    float importWarnScroll       = 0.0f;
    GameState::ImportResult pendingImportAnalysis;
#ifndef __EMSCRIPTEN__
    std::string pendingImportPath;
#endif

    // ── Custom difficulty sliders (right column) ──
    float sliderX = 400.0f;
    float sliderW = 970.0f;
    Vector2 mouse = {0, 0};
    bool mouseDown = false;
    bool suppressNextClick = true;
    Terrain editorSelectedTerrain = Terrain::Wall;
    bool editorPlacingZombie = false;
    bool editorEraseZombieMode = false;
    bool editorPlacingHuman = false;
    bool showConfirmEraseAllZombies = false;
    bool showConfirmResetMap = false;
    bool showConfirmResetTerrain = false;
    bool eraseAllZombiesJustOpened = false;
    bool resetMapJustOpened = false;
    bool resetTerrainJustOpened = false;
    ZombieType editorSelectedZombieType = ZombieType::Clever;   

#ifndef __EMSCRIPTEN__
    FileBrowser saveBrowser, loadBrowser;
    void drawFileBrowser(FileBrowser& fb, const char* title);
#endif

    bool showConfirmExitGame = false;
    bool showConfirmReturnHub = false;
    bool shouldQuit = false;
#ifndef __EMSCRIPTEN__
    bool wasFocused = true;
    int minimizeRestorePending = 0;
#endif
};
#ifdef __EMSCRIPTEN__
extern std::string g_wasm_import_content;
extern bool g_wasm_import_ready;
extern "C" void js_download_text(const char* filename, const char* content);
extern "C" void js_open_file_picker();
#endif
