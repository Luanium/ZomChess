#include "Localization.h"
#include "RaylibApp.h"
#include <cstdlib>
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <sstream>

#include "EmbeddedAssets.h"

#ifndef __EMSCRIPTEN__
void runSplashScreen(Font& gameFont);
#endif
#ifdef __EMSCRIPTEN__
#  include <emscripten/emscripten.h>
#  include <functional>

// ── WASM import buffer — JS writes here, C++ polls each frame ────────────────
std::string g_wasm_import_content;
bool g_wasm_import_ready = false;

extern "C" {
// Called from JS after the user picks a file
EMSCRIPTEN_KEEPALIVE
void wasm_receive_import(const char* content) {
    g_wasm_import_content = content ? content : "";
    g_wasm_import_ready   = true;
}
}

// JS: trigger a browser <a download> with the given text content
EM_JS(void, js_download_text, (const char* filename, const char* content), {
    var blob = new Blob([UTF8ToString(content)], {type: 'text/plain'});
    var a    = document.createElement('a');
    a.href   = URL.createObjectURL(blob);
    a.download = UTF8ToString(filename);
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    URL.revokeObjectURL(a.href);
});

// JS: open a file-picker, read the chosen .zom file as text,
// then call back into WASM via wasm_receive_import()
EM_JS(void, js_open_file_picker, (), {
    var input   = document.createElement('input');
    input.type  = 'file';
    input.accept = '.zom,text/plain';
    input.style.display = 'none';
    input.onchange = function(e) {
        var file = e.target.files[0];
        if (!file) return;
        var reader = new FileReader();
        reader.onload = function(ev) {
            var text = ev.target.result;
            var len  = lengthBytesUTF8(text) + 1;
            var buf  = _malloc(len);
            stringToUTF8(text, buf, len);
            _wasm_receive_import(buf);
            _free(buf);
        };
        reader.readAsText(file);
        document.body.removeChild(input);
    };
    document.body.appendChild(input);
    input.click();
});
#endif

Font RaylibApp::loadGameFont() {
    InitWindow(1400, 654, "ZomChess");
    SetTargetFPS(60);
#ifndef __EMSCRIPTEN__
    Image icon=LoadImageFromMemory(".png",zomchess_icon_png,static_cast<int>(zomchess_icon_png_len));
    if(icon.data){SetWindowIcon(icon);UnloadImage(icon);}
#endif


    // Use the same embedded font on every platform, without system paths.
    std::vector<int> codepoints;
    for(int c=32;c<=0x17f;++c)codepoints.push_back(c);
    for(int c=0x1ea0;c<=0x1ef9;++c)codepoints.push_back(c);
    for(int c: {0x1a0,0x1a1,0x1af,0x1b0,0x2013,0x2014,0x2500})codepoints.push_back(c);
    Font gameFont = LoadFontFromMemory(".ttf", font_noto_bold_ttf,
        static_cast<int>(font_noto_bold_ttf_len), 32, codepoints.data(), int(codepoints.size()));
    if (gameFont.texture.id == 0) gameFont = GetFontDefault();
    SetTextureFilter(gameFont.texture, TEXTURE_FILTER_BILINEAR);

#ifndef __EMSCRIPTEN__
    // Splash screen uses a blocking loop — skip on WASM where blocking is not allowed.
    // The browser's loading indicator serves the same purpose while the WASM module loads.
    runSplashScreen(gameFont);
#endif
    return gameFont;
}

RaylibApp::RaylibApp() : gameFont(loadGameFont()) {
    archive.load();
    state.use_vietnamese=localization::loadLanguage();
    const char* artName = std::getenv("ZOMCHESS_ART_STYLE");
    boardArt.init(art::style(artName ? artName : "contrast"));
#ifdef __EMSCRIPTEN__
    initWebSplash();
#endif
    AudioManager& audio = AudioManager::getInstance();
    audio.loadMusicFromMemory("menu",    menu_theme_ogg,    menu_theme_ogg_len);
    audio.loadMusicFromMemory("battle",  battle_theme_ogg,  battle_theme_ogg_len);
    audio.loadMusicFromMemory("victory", victory_theme_ogg, victory_theme_ogg_len);
    audio.loadMusicFromMemory("defeat",  defeat_theme_ogg,  defeat_theme_ogg_len);
    audio.playMusic("menu");
#ifdef __EMSCRIPTEN__
    // On WASM: don't play music yet — splash scene will trigger it on transition
    AudioManager::getInstance().stopMusic();
#endif
#ifndef __EMSCRIPTEN__
    guideSections = loadGuide(resolveGuidePath());
#else
    guideSections = loadGuide("");
#endif
    SetExitKey(KEY_NULL);
}
bool RaylibApp::drawCheckbox(Vector2 mouse,bool clicked,float x,float y,bool checked,const char* label,int fontSize){
    ::drawCheckbox(mouse,false,x,y,checked,"",fontSize);
    auto text=localization::translate(label?label:"",state.use_vietnamese);
    DrawTextEx(gameFont,text.c_str(),{x+30,y+(22-fontSize)/2.f},float(fontSize),1,RAYWHITE);
    return clicked&&CheckCollisionPointRec(mouse,{x,y,30+MeasureTextEx(gameFont,text.c_str(),float(fontSize),1).x,22});
}
void RaylibApp::DrawText(const char* text, float x, float y, float size, Color color) {
    auto localized=localization::translate(text,state.use_vietnamese);
    DrawTextEx(gameFont, localized.c_str(), {x,y}, size, 1.0f, color);
}
void RaylibApp::drawCenteredText(const char* text, Rectangle box, float fontSize, Color color) {
    auto localized=localization::translate(text,state.use_vietnamese);
    text=localized.c_str();
    while(fontSize>11 && MeasureTextEx(gameFont,text,fontSize,1).x>box.width-6)--fontSize;
    Vector2 sz = MeasureTextEx(gameFont, text, fontSize, 1.0f);
    float tx = box.x + (box.width - sz.x) / 2.0f;
    float ty = box.y + (box.height - sz.y) / 2.0f;
    DrawTextEx(gameFont, text, Vector2{tx, ty}, fontSize, 1.0f, color);
}
void RaylibApp::centerViewOnHuman() {
    int maxVX = std::max(0, state.width - VIEW_CELLS);
    int maxVY = std::max(0, state.height - VIEW_CELLS);
    viewX = std::max(0, std::min(state.human.pos.x - VIEW_CELLS / 2, maxVX));
    viewY = std::max(0, std::min(state.human.pos.y - VIEW_CELLS / 2, maxVY));
}
#ifndef __EMSCRIPTEN__
std::string RaylibApp::resolveGuidePath() {
    // 1. Next to the binary (normal installed / build-output location)
    std::string next_to_bin = std::string(GetApplicationDirectory()) + "assets/guide.txt";
    if (fs::exists(next_to_bin)) return next_to_bin;
    // 2. Source tree (working directory when launched from the project root)
    if (fs::exists("assets/guide.txt")) return "assets/guide.txt";
    return next_to_bin;
}
#endif

void RaylibApp::frame() {
        bool closeRequested = WindowShouldClose();
        float dtSeconds = GetFrameTime();
        AudioManager::getInstance().updateMusic();
        if(paletteTogglePending||IsKeyPressed(KEY_F6)){
            paletteTogglePending=false;
            boardArt.init(art::nextStyle(boardArt.name()));
        }

#ifdef __EMSCRIPTEN__
        // Poll for pending file import from JS file-picker callback
        if (g_wasm_import_ready) {
            g_wasm_import_ready = false;
            if (!g_wasm_import_content.empty()) {
                // Analyze first, then show the same warn/confirm popup as native
                pendingImportAnalysis = state.analyze_from_string(g_wasm_import_content);
                pendingImportAnalysis.file_opened = true;
                showImportWarnPopup   = true;
                importWarnJustOpened  = true;
                importWarnScroll      = 0.0f;
                // g_wasm_import_content kept until user confirms
            }
        }
#endif

#ifndef __EMSCRIPTEN__
        // Browser tabs don't have minimize/restore — skip on WASM
        bool isFocusedNow = IsWindowFocused();
        if (isFocusedNow && !wasFocused && minimizeRestorePending == 0) {
            minimizeRestorePending = 2;
        }
        wasFocused = isFocusedNow;

        if (minimizeRestorePending > 0) {
            minimizeRestorePending--;
            if (minimizeRestorePending == 1) {
                ToggleFullscreen();
            } else if (minimizeRestorePending == 0) {
                ToggleFullscreen();
            }
        }
#endif

        mouse = GetMousePosition();
        bool mouseDownRaw = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        if (suppressNextClick) {
            if (!mouseDownRaw) suppressNextClick = false;
        }
        mouseClicked = !suppressNextClick && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        mouseDown = !suppressNextClick && mouseDownRaw;

        if (closeRequested && !showConfirmExitGame && !showConfirmReturnHub) {
            if (state.current_scene == GameScene::Playing || state.current_scene == GameScene::MapEditor) {
                showConfirmExitGame = true;
            } else {
                shouldQuit = true;
                // Note: no 'break' here — on WASM the while loop is a lambda,
                // so we just let the frame return and shouldQuit stops future frames.
            }
        }

#ifdef __EMSCRIPTEN__
    if (state.current_scene == GameScene::Splash) { webSplash(dtSeconds); return; }
#endif
    if (state.current_scene == GameScene::MainMenu) { endingElapsed=0.f; mainMenu(dtSeconds); return; }
    if (state.current_scene == GameScene::MapEditor) { mapEditor(); return; }
    bool fileModal=showHistory;
    if(showHistory&&IsKeyPressed(KEY_ESCAPE)){showHistory=false;mouseClicked=false;}
    if(mouseClicked&&!showGuide&&!showConfirmExitGame&&!showConfirmReturnHub&&!showHistory&&CheckCollisionPointRec(mouse,historyBtn)){showHistory=true;historyScroll=0;fileModal=true;mouseClicked=false;}
#ifndef __EMSCRIPTEN__
    fileModal=fileModal||saveBrowser.is_open;
    if(fileModal && IsKeyPressed(KEY_ESCAPE)){saveBrowser.is_open=false;mouseClicked=false;}
#endif
    const bool tutorialConsumed=!fileModal&&training.active&&handleTutorialInput();
    if(state.current_scene!=GameScene::Playing)return;
    if(!tutorialConsumed&&!fileModal)handlePlayingInput();
#ifndef __EMSCRIPTEN__
    fileModal=fileModal||saveBrowser.is_open;
#endif
    if(!fileModal)state.advance_frame(dtSeconds, showConfirmReturnHub || showConfirmExitGame || (training.active&&training.complete));
    if(training.active&&!fileModal)training.update(state);
    if(!training.active&&(state.game_over||state.game_won)){
        if(endingElapsed==0.f)centerViewOnHuman();
        if(!fileModal&&!showConfirmExitGame&&!showConfirmReturnHub)
            endingElapsed+=dtSeconds;
    }else endingElapsed=0.f;
    BeginDrawing();
    ClearBackground({17,21,19,255});
    renderBoard();
    if(training.active)renderTutorialBoard();
    renderEffects();
    renderScrollbars();
    renderPanel();
    if(training.active)renderTutorial();
    if(showHistory)renderHistory();
    else renderOverlays();
#ifndef __EMSCRIPTEN__
    drawFileBrowser(saveBrowser,"Export Current Game (.zom)");
#endif
    EndDrawing();
#ifdef __EMSCRIPTEN__
    if (shouldQuit) emscripten_cancel_main_loop();
#endif
}

void RaylibApp::run() {
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg([](void* app) { static_cast<RaylibApp*>(app)->frame(); }, this, 0, 1);
#else
    while (!shouldQuit) frame();
    if (gameFont.texture.id != GetFontDefault().texture.id) UnloadFont(gameFont);
    boardArt.release();
    AudioManager::getInstance().shutdown();
    CloseWindow();
#endif
}
