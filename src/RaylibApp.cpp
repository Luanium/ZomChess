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

#ifdef __EMSCRIPTEN__
    // On WASM: load only printable ASCII (codepoints 32-126) to keep the
    // font texture atlas small enough for WebGL (max 4096x4096).
    // NotoSans has 2000+ glyphs — loading all of them creates an atlas that
    // exceeds WebGL texture limits on many devices.
    Font gameFont;
    {
        int cp_count = 95; // ' ' (32) through '~' (126)
        int codepoints[95];
        for (int i = 0; i < cp_count; i++) codepoints[i] = 32 + i;
        gameFont = LoadFontFromMemory(".ttf",
                       font_noto_bold_ttf, (int)font_noto_bold_ttf_len,
                       32, codepoints, cp_count);
    }
    if (gameFont.texture.id == 0) gameFont = GetFontDefault();
#else
    Font gameFont = LoadFontEx("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf", 32, nullptr, 0);
    if (gameFont.texture.id == 0) {
        gameFont = LoadFontEx("/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf", 32, nullptr, 0);
    }
    if (gameFont.texture.id == 0) {
        gameFont = GetFontDefault();
    }
#endif
    SetTextureFilter(gameFont.texture, TEXTURE_FILTER_BILINEAR);

#ifndef __EMSCRIPTEN__
    // Splash screen uses a blocking loop — skip on WASM where blocking is not allowed.
    // The browser's loading indicator serves the same purpose while the WASM module loads.
    runSplashScreen(gameFont);
#endif
    return gameFont;
}

RaylibApp::RaylibApp() : gameFont(loadGameFont()) {
    const char* artName = std::getenv("ZOMCHESS_ART_STYLE");
    boardArt.init(art::style(artName ? artName : "wasteland"));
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
void RaylibApp::DrawText(const char* text, float x, float y, float size, Color color) {
    DrawTextEx(gameFont, text, {x,y}, size, 1.0f, color);
}
void RaylibApp::drawCenteredText(const char* text, Rectangle box, float fontSize, Color color) {
    Vector2 sz = MeasureTextEx(gameFont, text, fontSize, 1.0f);
    float tx = box.x + (box.width - sz.x) / 2.0f;
    float ty = box.y + (box.height - sz.y) / 2.0f;
    DrawTextEx(gameFont, text, (Vector2){tx, ty}, fontSize, 1.0f, color);
}
void RaylibApp::centerViewOnHuman() {
    int maxVX = std::max(0, state.width - VIEW_CELLS);
    int maxVY = std::max(0, state.height - VIEW_CELLS);
    viewX = std::max(0, std::min(state.human.pos.x - VIEW_CELLS / 2, maxVX));
    viewY = std::max(0, std::min(state.human.pos.y - VIEW_CELLS / 2, maxVY));
}
void RaylibApp::drawSlider(const char* label, int* val, int minV, int maxV, float y, Color barColor) {
    DrawText(TextFormat("%s: %d", label, *val), (int)sliderX, (int)y, 16, RAYWHITE);
    Rectangle track = { sliderX, y + 22, sliderW, 8 };
    DrawRectangleRounded(track, 0.5f, 4, (Color){40,40,40,255});
    float pct = (float)(*val - minV) / (float)(maxV - minV);
    Rectangle fill = { sliderX, y + 22, sliderW * pct, 8 };
    DrawRectangleRounded(fill, 0.5f, 4, barColor);
    float knobX = sliderX + sliderW * pct;
    DrawCircle((int)knobX, (int)(y + 26), 6.0f, RAYWHITE);
    if (mouseDown && CheckCollisionPointRec(mouse, (Rectangle){sliderX - 10, y, sliderW + 20, 36})) {
        float p = (mouse.x - sliderX) / sliderW;
        p = std::max(0.0f, std::min(1.0f, p));
        *val = minV + (int)std::round(p * (maxV - minV));
    }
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
        if(IsKeyPressed(KEY_F6)) boardArt.init(art::nextStyle(boardArt.name()));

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
    if (state.current_scene == GameScene::MainMenu) { mainMenu(dtSeconds); return; }
    if (state.current_scene == GameScene::MapEditor) { mapEditor(); return; }
    const bool tutorialConsumed=training.active&&handleTutorialInput();
    if(state.current_scene!=GameScene::Playing)return;
    if(!tutorialConsumed)handlePlayingInput();
    state.advance_frame(dtSeconds, showConfirmReturnHub || showConfirmExitGame || (training.active&&training.complete));
    if(training.active)training.update(state);
    BeginDrawing();
    ClearBackground({22,23,25,255});
    renderBoard();
    if(training.active)renderTutorialBoard();
    renderEffects();
    renderScrollbars();
    renderPanel();
    if(training.active)renderTutorial();
    renderOverlays();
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
