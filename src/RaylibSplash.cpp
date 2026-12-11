#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <sstream>

#include "EmbeddedAssets.h"
#ifdef __EMSCRIPTEN__
// ── WASM splash state — driven by the main loop instead of a blocking function
static Font g_bigFont; // loaded in main(), used by splash scene
struct WasmSplashState {
    float elapsed        = 0.f;
    bool  fadeOut        = false;
    float fadeOutTimer   = 0.f;
    float titleBaselineY = 0.f;
    float dripSpawnTimer = 0.f;
    float dripSpawnInterval = 0.4f;

    struct Drip {
        float x, tailY, headY, speed, maxLen;
        bool tailFalling; float tailFallY;
    };
    std::vector<Drip> drips;

    struct Particle { float x,y,vx,vy,life,maxLife,radius; unsigned char r,g,b; };
    std::vector<Particle> parts;

    void init(int W, int H) {
        srand(42);
        auto rf=[](float lo,float hi){return lo+(hi-lo)*(rand()/(float)RAND_MAX);};
        parts.resize(120);
        for (auto& p : parts) {
            p.x=rf(0,W); p.y=rf(0,H);
            p.vx=rf(-8,8); p.vy=rf(-20,-4);
            float l=rf(1.5f,6.f); p.life=l; p.maxLife=l;
            p.radius=rf(1.f,3.2f);
            int c=rand()%3;
            if(c==0){p.r=200;p.g=20;p.b=20;}
            else if(c==1){p.r=40;p.g=160;p.b=80;}
            else{p.r=220;p.g=190;p.b=60;}
        }
    }
};
static WasmSplashState g_splash;
static bool g_splash_inited = false;
#endif

#ifndef __EMSCRIPTEN__
//
// Layout (top → bottom):
//   [fog + chessboard floor]
//   [zombie-pawn silhouettes left & right]
//   ── TITLE: "Zom" (blood-red glow) + "Chess" (ivory/gold glow) ──
//   [blood-drip ribbons below "Zom"]
//   [tagline]
//   [♟ · · · ♟ ornament divider]
//   [Created by  |  Music credit]
//   [version bottom-right]
//   [Press any key — blinking]
//   [scanline overlay for cinematic depth]
// ─────────────────────────────────────────────────────────────────────────────

// Tiny particle for ambient dust/blood specks
struct SplashParticle {
    float x, y, vx, vy, life, maxLife, radius;
    unsigned char r, g, b;
};

void runSplashScreen(Font& gameFont) {
    // ── Load large-atlas font from embedded bytes (fully self-contained) ──
    // font_noto_bold_ttf / font_noto_bold_ttf_len are generated at build time
    // from assets/fonts/NotoSans-Bold.ttf by scripts/embed_assets.py.
    // fileType must be ".ttf" so Raylib picks the right decoder.
    int titleCodepoints[] = {'Z', 'o', 'm', 'C', 'h', 'e', 's', '?', ' '};
    Font bigFont = LoadFontFromMemory(".ttf",
                       font_noto_bold_ttf, (int)font_noto_bold_ttf_len,
                       210, titleCodepoints, static_cast<int>(std::size(titleCodepoints)));
    if (bigFont.texture.id == 0) bigFont = gameFont; // should never happen
    SetTextureFilter(bigFont.texture, TEXTURE_FILTER_BILINEAR);

    const float DURATION      = 8.0f;
    const float FADE_IN       = 1.0f;
    const float FADE_OUT      = 0.7f;
    float elapsed = 0.0f;
    bool  fadeOut = false;
    float fadeOutTimer = 0.0f;

    // ── Seed ambient particles ──────────────────────────────────────────────
    const int PART_COUNT = 120;
    std::vector<SplashParticle> parts(PART_COUNT);
    {
        srand(42);
        auto rf = [](float lo, float hi) { return lo + (hi - lo) * (rand() / (float)RAND_MAX); };
        for (auto& p : parts) {
            int W2 = GetScreenWidth(), H2 = GetScreenHeight();
            p.x = rf(0, (float)W2);  p.y = rf(0, (float)H2);
            p.vx = rf(-8.f, 8.f);    p.vy = rf(-20.f, -4.f); // drift upward
            float l = rf(1.5f, 6.f); p.life = l; p.maxLife = l;
            p.radius = rf(1.0f, 3.2f);
            int col = rand() % 3;
            if (col == 0) { p.r=200; p.g=20;  p.b=20;  } // blood red
            else if (col==1){ p.r=40;  p.g=160; p.b=80;  } // zombie green
            else             { p.r=220; p.g=190; p.b=60;  } // gold dust
        }
    }

    // ── Blood-drip state ──────────────────────────────────────────────────
    // Each drip starts at the bottom edge of the "Zom" text and falls slowly.
    // 'tailY' = top of drip trail, 'headY' = current leading tip.
    // Speed is slow (blood is thick): 30–70 px/s.
    struct Drip {
        float x;          // horizontal position
        float tailY;      // where the drip peels off (fixed, = title baseline)
        float headY;      // current tip position (moves downward)
        float speed;      // px per second
        float maxLen;     // maximum trail length before the tail also starts falling
        bool  tailFalling;// once max length reached, tail follows head
        float tailFallY;  // where tail started falling from
    };
    std::vector<Drip> drips;
    float dripSpawnTimer = 0.f;
    float dripSpawnInterval = 0.4f; // seconds between new drips
    // Title metrics pre-computed once (approximate; refined each frame)
    // We'll set titleBaselineY properly once we have W/H inside the loop.
    float titleBaselineY = 0.f; // set on first frame

    while (true) {
        if (WindowShouldClose()) return;
        if (GetKeyPressed() != 0 || IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (!fadeOut) { fadeOut = true; }
        }

        float dt = GetFrameTime();
        elapsed += dt;
        if (fadeOut) {
            fadeOutTimer += dt;
            if (fadeOutTimer >= FADE_OUT) break;
        } else if (elapsed >= DURATION) {
            fadeOut = true;
        }

        // Global alpha
        float alpha = 1.0f;
        if (elapsed < FADE_IN)   alpha = elapsed / FADE_IN;
        if (fadeOut)             alpha = 1.0f - (fadeOutTimer / FADE_OUT);
        alpha = (alpha < 0.f) ? 0.f : (alpha > 1.f) ? 1.f : alpha;
        unsigned char a = (unsigned char)(alpha * 255);

        int W = GetScreenWidth();
        int H = GetScreenHeight();

        // ── Update particles ──────────────────────────────────────────────
        {
            auto rf = [](float lo, float hi) { return lo + (hi - lo) * (rand() / (float)RAND_MAX); };
            for (auto& p : parts) {
                p.x += p.vx * dt; p.y += p.vy * dt; p.life -= dt;
                if (p.life <= 0.f) {
                    p.x = rf(0, (float)W); p.y = (float)H + 10.f;
                    p.vx = rf(-8.f, 8.f);  p.vy = rf(-20.f, -4.f);
                    float l = rf(1.5f, 6.f); p.life = l; p.maxLife = l;
                }
            }
        }

        // ── Update blood drips ────────────────────────────────────────────
        // Set baseline Y on first frame
        if (titleBaselineY == 0.f)
            titleBaselineY = (H - 260.f) * 0.5f - H * 0.06f + 260.f - 4.f;

        // Update existing drips
        for (auto& d : drips) {
            d.headY += d.speed * dt;
            float currentLen = d.headY - d.tailY;
            if (!d.tailFalling && currentLen > d.maxLen) {
                d.tailFalling = true;
                d.tailFallY = d.tailY;
            }
            if (d.tailFalling)
                d.tailY += d.speed * 0.92f * dt; // tail chases head slightly slower
        }
        // Remove drips that have fully scrolled off screen
        drips.erase(std::remove_if(drips.begin(), drips.end(),
            [&](const Drip& d){ return d.tailY > H + 40.f; }), drips.end());

        // Spawn new drips — only during the "Zom" half of the title width
        dripSpawnTimer += dt;
        if (dripSpawnTimer >= dripSpawnInterval && (int)drips.size() < 10) {
            dripSpawnTimer = 0.f;
            dripSpawnInterval = 0.25f + (rand() % 60) / 100.f; // 0.25–0.85s
            // "Zom" occupies roughly left half of title block; sample within it
            int W2 = GetScreenWidth();
            const float titleSize2 = 260.f;
            Vector2 zsz2 = MeasureTextEx(bigFont, "Zom", titleSize2, 2.f);
            float titleX2 = (W2 - (zsz2.x + MeasureTextEx(bigFont, "Chess", titleSize2, 2.f).x)) * 0.5f;            Drip d;
            d.x = titleX2 + 8.f + (rand() % (int)(zsz2.x - 16.f));
            d.tailY = titleBaselineY;
            d.headY = titleBaselineY + 2.f;
            d.speed = 32.f + (rand() % 38); // 32–70 px/s
            d.maxLen = 28.f + (rand() % 55); // trail length 28–83px
            d.tailFalling = false;
            d.tailFallY = d.tailY;
            drips.push_back(d);
        }

        BeginDrawing();
        ClearBackground((Color){8, 8, 10, 255});

        // ── 1. Full-screen chessboard — square cells, centered ───────────────
        {
            // Cell size = largest square that fits evenly; board is centered.
            const int COLS = 14;
            float cellSz = (float)W / COLS;   // derive from width
            int ROWS = (int)ceilf((float)H / cellSz) + 2; // enough rows to fill height
            float boardH = ROWS * cellSz;
            float startY = -fmodf(elapsed * 14.f, cellSz * 2.f); // scroll by 2 cell heights
            for (int r = 0; r < ROWS; ++r) {
                for (int c = 0; c < COLS; ++c) {
                    bool dark = ((r + c) % 2 == 0);
                    Color cc = dark ? (Color){14, 12, 17, a} : (Color){28, 25, 34, a};
                    DrawRectangle((int)(c * cellSz), (int)(startY + r * cellSz),
                                  (int)(cellSz + 1.f), (int)(cellSz + 1.f), cc);
                }
            }
            // Darken centre to keep text readable
            DrawRectangleGradientV(0, 0, W, H, (Color){0,0,0,120}, (Color){0,0,0,70});
        }

        // ── 4. Ambient particles (dust, blood specks, gold motes) ──────────
        for (const auto& p : parts) {
            float ratio = p.life / p.maxLife;
            unsigned char pa = (unsigned char)(ratio * 180.f * alpha);
            DrawCircleV((Vector2){p.x, p.y}, p.radius,
                        (Color){p.r, p.g, p.b, pa});
        }

        // ── 5. Ambient particles only (zombie pawns removed) ─────────────

        // ── 6. TITLE: "Zom" (blood-red) + "Chess" (ivory/gold) ─────────────
        // ── 6. TITLE: "Zom" (blood-red) + "Chess" (ivory/gold) ─────────────
        // Uses bigFont (210px atlas) — crisp and self-contained.
        {
            const float titleSize = 260.f;  // BIG — fills horizontal space
            const float spacing   = 2.f;

            const char* ZOM   = "Zom";
            const char* CHESS = "Chess";
            Vector2 zsz = MeasureTextEx(bigFont, ZOM,   titleSize, spacing);
            Vector2 csz = MeasureTextEx(bigFont, CHESS, titleSize, spacing);
            float totalW = zsz.x + csz.x;
            float titleX = (W - totalW) * 0.5f;
            // Vertically centred slightly above middle
            float titleY = (H - titleSize) * 0.5f - H * 0.06f;

            float pulse_z  = 0.92f + 0.08f * sinf(elapsed * 2.6f);
            float pulse_c  = 0.94f + 0.06f * sinf(elapsed * 3.1f + 1.0f);

            // ── GLOWING BORDER effect ────────────────────────────────────
            // Strategy: draw the text many times at increasing offsets with
            // a bright saturated colour and decreasing alpha — this creates
            // a thick, luminous halo that looks like a glowing outline.

            // Outer soft bloom (large spread, low alpha)
            for (int r = 18; r >= 6; r -= 3) {
                unsigned char ba = (unsigned char)(alpha * (8 + (18-r)));
                for (int dx = -r; dx <= r; dx += r) {
                    for (int dy = -r; dy <= r; dy += r) {
                        if (dx == 0 && dy == 0) continue;
                        DrawTextEx(bigFont, ZOM,
                            (Vector2){titleX+dx, titleY+dy}, titleSize, spacing,
                            (Color){255, 60, 60, ba});
                        DrawTextEx(bigFont, CHESS,
                            (Vector2){titleX+zsz.x+dx, titleY+dy}, titleSize, spacing,
                            (Color){255, 220, 80, ba});
                    }
                }
            }
            // Inner bright ring (tight offset, high alpha = the actual glowing edge)
            for (int r = 4; r >= 1; r--) {
                unsigned char ba = (unsigned char)(alpha * (60 + r * 20));
                for (int dx = -r; dx <= r; dx++) {
                    for (int dy = -r; dy <= r; dy++) {
                        if (dx == 0 && dy == 0) continue;
                        DrawTextEx(bigFont, ZOM,
                            (Vector2){titleX+dx, titleY+dy}, titleSize, spacing,
                            (Color){255, 80, 80, ba});
                        DrawTextEx(bigFont, CHESS,
                            (Vector2){titleX+zsz.x+dx, titleY+dy}, titleSize, spacing,
                            (Color){255, 230, 100, ba});
                    }
                }
            }

            // — Main fill — drawn last so it sits on top of all glow layers
            DrawTextEx(bigFont, ZOM,
                (Vector2){titleX, titleY}, titleSize, spacing,
                (Color){255, (unsigned char)(30*pulse_z), (unsigned char)(30*pulse_z), a});
            DrawTextEx(bigFont, CHESS,
                (Vector2){titleX + zsz.x, titleY}, titleSize, spacing,
                (Color){(unsigned char)(255*pulse_c), (unsigned char)(248*pulse_c), (unsigned char)(200*pulse_c), a});

            // ── Blood drips below "Zom" ──────────────────────────────────
            for (const auto& d : drips) {
                float trailTop = d.tailY;
                float trailBot = d.headY;
                float trailLen = trailBot - trailTop;
                if (trailLen <= 0.f) continue;
                const int STEPS = (int)trailLen;
                for (int s = 0; s < STEPS; ++s) {
                    float t = (float)s / (float)(STEPS > 1 ? STEPS - 1 : 1);
                    float w = 4.f - t * 3.f;
                    float py = trailTop + s;
                    float opT = (t < 0.15f) ? t / 0.15f : 1.f;
                    float opB = (t > 0.85f) ? (1.f - t) / 0.15f : 1.f;
                    unsigned char da = (unsigned char)(alpha * opT * opB * 220);
                    DrawRectangle((int)(d.x - w * 0.5f), (int)py, (int)(w + 0.5f), 2,
                                  (Color){200, 8, 8, da});
                }
                float bulgeR = 4.5f - (trailLen / d.maxLen) * 1.5f;
                if (bulgeR < 2.f) bulgeR = 2.f;
                DrawCircle((int)d.x, (int)trailBot, bulgeR,
                           (Color){210, 10, 10, (unsigned char)(alpha * 230)});
            }
        }

        // ── 7. Tagline ────────────────────────────────────────────────────
        {
            const char* tagline = "EVERY WRONG MOVE LEADS YOU TO DEATH";
            float tagSize = 26.f;
            float tagSpacing = 3.2f;
            Vector2 tsz2 = MeasureTextEx(gameFont, tagline, tagSize, tagSpacing);
            float tagX = (W - tsz2.x) * 0.5f;
            float tagY = (H - 260.f) * 0.5f - H * 0.06f + 260.f + 22.f;
            float flicker = 0.82f + 0.18f * sinf(elapsed * 1.9f);
            DrawTextEx(gameFont, tagline, (Vector2){tagX - 2.f, tagY + 1.f},
                tagSize, tagSpacing,
                (Color){180, 0, 0, (unsigned char)(a * 0.35f * flicker)});
            DrawTextEx(gameFont, tagline, (Vector2){tagX, tagY},
                tagSize, tagSpacing,
                (Color){215, 210, 200, (unsigned char)(a * flicker)});
        }

        // ── 8. "Press any key" blinking prompt ───────────────────────────
        {
            float blink = 0.45f + 0.55f * sinf(elapsed * 3.8f);
            const char* prompt = "Press any key or click to continue...";
            float pSize = 20.f;
            Vector2 psz = MeasureTextEx(gameFont, prompt, pSize, 1.2f);
            DrawTextEx(gameFont, prompt,
                (Vector2){(W - psz.x)*0.5f, H * 0.885f},
                pSize, 1.2f,
                (Color){155, 155, 160, (unsigned char)(blink * alpha * 220)});
        }

        // ── 9. Zombie claw-scratch animation (right side, mid-height) ────────
        // Appears at elapsed >= DURATION*0.5.
        // Four parallel slash marks, each shaped like a bear-claw gouge:
        // narrow at both tips, widest in the middle (lentil / spindle silhouette).
        // Drawn by stacking many thin horizontal slices whose width follows sin().
        {
            const float CLAW_START = DURATION * 0.5f;
            if (elapsed >= CLAW_START) {
                float claw_t = elapsed - CLAW_START;

                // Anchor: right side, roughly mid-height
                const float AX    = W * 0.875f;
                const float AY    = H * 0.52f;   // moved up vs previous
                const float ANGLE = 2.05f;        // ~117° — slashes down-left
                // Short marks — bear claw is compact, not a long slash
                const float SCRATCH_LEN = H * 0.22f;
                float sdx = cosf(ANGLE) * SCRATCH_LEN;
                float sdy = sinf(ANGLE) * SCRATCH_LEN;

                // Perpendicular direction (for spacing parallel claws)
                float perp_dx = -sinf(ANGLE);
                float perp_dy =  cosf(ANGLE);
                const float SPACING   = 22.f; // gap between claws
                const int   N_CLAWS   = 4;
                const float DRAW_DUR  = 0.10f;
                // Max half-width of each gouge at its thickest point
                const float MAX_WIDTH = 7.f;

                for (int ci = 0; ci < N_CLAWS; ++ci) {
                    float offset = SPACING * (ci - (N_CLAWS - 1) * 0.5f);
                    float sx = AX + perp_dx * offset; // start point (tip 1)
                    float sy = AY + perp_dy * offset;
                    float ex = sx + sdx;              // end point (tip 2)
                    float ey = sy + sdy;

                    float draw_t = claw_t; // all claws appear simultaneously
                    if (draw_t <= 0.f) continue;

                    float vis = draw_t / DRAW_DUR;  // 0→1 draw-in progress
                    if (vis > 1.f) vis = 1.f;

                    unsigned char scratch_a = (unsigned char)(alpha * 215);

                    // Draw the gouge as N_SLICES stacked segments.
                    // Each segment's thickness = MAX_WIDTH * sin(π * t) where
                    // t = slice position along the mark (0=tip1, 1=tip2).
                    // Only draw up to 'vis' fraction of the mark length.
                    const int N_SLICES = 60;
                    int visible_slices = (int)(N_SLICES * vis);

                    for (int si = 0; si < visible_slices; ++si) {
                        float t0 = (float) si      / N_SLICES;
                        float t1 = (float)(si + 1) / N_SLICES;
                        float tm = (t0 + t1) * 0.5f;

                        // Width profile: sin gives 0 at both tips, 1 at centre
                        float w = MAX_WIDTH * sinf(3.1415926f * tm);

                        // Position along the mark
                        float px = sx + (ex - sx) * tm;
                        float py = sy + (ey - sy) * tm;

                        // Perpendicular offset for the width
                        float nx = perp_dx * w;
                        float ny = perp_dy * w;

                        Vector2 p1 = { px - nx, py - ny };
                        Vector2 p2 = { px + nx, py + ny };

                        // Outer glow layer
                        float glow_w = w * 1.7f;
                        Vector2 g1 = { px - perp_dx*glow_w, py - perp_dy*glow_w };
                        Vector2 g2 = { px + perp_dx*glow_w, py + perp_dy*glow_w };
                        DrawLineEx(g1, g2, 2.f,
                            (Color){140, 0, 0, (unsigned char)(scratch_a * 0.30f)});

                        // Core dark-red gouge
                        DrawLineEx(p1, p2,
                            (si == 0 || si == visible_slices - 1) ? 1.f : 2.f,
                            (Color){210, 25, 25, scratch_a});

                        // Bright centre highlight (inner light streak)
                        float hw = w * 0.28f;
                        Vector2 h1 = { px - perp_dx*hw, py - perp_dy*hw };
                        Vector2 h2 = { px + perp_dx*hw, py + perp_dy*hw };
                        DrawLineEx(h1, h2, 1.f,
                            (Color){255, 160, 160, (unsigned char)(scratch_a * 0.55f)});
                    }

                    // White-hot flash sweeping along during draw-in
                    if (vis < 1.f) {
                        float tip_x = sx + (ex - sx) * vis;
                        float tip_y = sy + (ey - sy) * vis;
                        float flash_r = MAX_WIDTH * 1.2f;
                        DrawCircle((int)tip_x, (int)tip_y, flash_r,
                            (Color){255, 220, 220, (unsigned char)(alpha * 160 * (1.f - vis))});
                    }

                    // Blood drips — one drip per claw, from the centre of the gouge
                    if (vis >= 1.f) {
                        float drip_t = draw_t - DRAW_DUR;
                        float drip_delay = ci * 0.15f;
                        float dt2 = drip_t - drip_delay;
                        if (dt2 > 0.f) {
                            // Origin: midpoint of the scratch
                            float ox = (sx + ex) * 0.5f;
                            float oy = (sy + ey) * 0.5f;

                            float head_y = oy + dt2 * 50.f;
                            float tail_y = oy;
                            float trail  = head_y - tail_y;
                            const float MAX_TRAIL = 55.f;
                            if (trail > MAX_TRAIL) {
                                tail_y = head_y - MAX_TRAIL;
                                trail  = MAX_TRAIL;
                            }

                            int steps = (int)trail;
                            for (int s = 0; s < steps; ++s) {
                                float st = (float)s / (steps > 1 ? steps - 1 : 1);
                                float sw = 4.f - st * 3.f;
                                float opT = st < 0.12f ? st / 0.12f : 1.f;
                                float opB = st > 0.85f ? (1.f - st) / 0.15f : 1.f;
                                unsigned char da = (unsigned char)(alpha * opT * opB * 210);
                                DrawRectangle((int)(ox - sw * 0.5f), (int)(tail_y + s),
                                              (int)(sw + 0.5f), 2,
                                              (Color){200, 8, 8, da});
                            }
                            float bR = 4.f - (trail / MAX_TRAIL) * 2.f;
                            if (bR < 1.5f) bR = 1.5f;
                            DrawCircle((int)ox, (int)head_y, bR,
                                (Color){210, 10, 10, (unsigned char)(alpha * 225)});
                        }
                    }
                }
            }
        }

        // ── 10. Scanline overlay ─────────────────────────────────────────
        {
            unsigned char sl_a = (unsigned char)(alpha * 22);
            for (int y2 = 0; y2 < H; y2 += 3) {
                DrawRectangle(0, y2, W, 1, (Color){0, 0, 0, sl_a});
            }
        }

        EndDrawing();
    }
    if (bigFont.texture.id != gameFont.texture.id)
        UnloadFont(bigFont);
}

#else
void RaylibApp::initWebSplash() {
    state.current_scene = GameScene::Splash; // WASM uses in-loop splash
    // Load big font for crisp title rendering in splash scene
    {
        int codepoints[] = {'Z', 'o', 'm', 'C', 'h', 'e', 's', '?', ' '};
        int cp_count = static_cast<int>(std::size(codepoints));
        g_bigFont = LoadFontFromMemory(".ttf",
                        font_noto_bold_ttf, (int)font_noto_bold_ttf_len,
                        260, codepoints, cp_count);
        if (g_bigFont.texture.id == 0) g_bigFont = gameFont;
        SetTextureFilter(g_bigFont.texture, TEXTURE_FILTER_BILINEAR);
    }
}
void RaylibApp::webSplash(float dtSeconds) {
    int W = GetScreenWidth();
    int H = GetScreenHeight();
    if (!g_splash_inited) {
        g_splash.init(W, H);
        g_splash_inited = true;
    }

    const float DURATION = 8.f, FADE_IN = 1.f, FADE_OUT = 0.7f;

    // Skip on any key/click
    if (GetKeyPressed() != 0 || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        g_splash.fadeOut = true;

    g_splash.elapsed += dtSeconds;
    if (g_splash.fadeOut) {
        g_splash.fadeOutTimer += dtSeconds;
        if (g_splash.fadeOutTimer >= FADE_OUT) {
            state.current_scene = GameScene::MainMenu;
            AudioManager::getInstance().playMusic("menu");
        }
    } else if (g_splash.elapsed >= DURATION) {
        g_splash.fadeOut = true;
    }

    float alpha = 1.f;
    if (g_splash.elapsed < FADE_IN) alpha = g_splash.elapsed / FADE_IN;
    if (g_splash.fadeOut) alpha = 1.f - (g_splash.fadeOutTimer / FADE_OUT);
    alpha = std::max(0.f, std::min(1.f, alpha));
    unsigned char a = (unsigned char)(alpha * 255);

    // Update particles
    {
        auto rf=[](float lo,float hi){return lo+(hi-lo)*(rand()/(float)RAND_MAX);};
        for (auto& p : g_splash.parts) {
            p.x+=p.vx*dtSeconds; p.y+=p.vy*dtSeconds; p.life-=dtSeconds;
            if (p.life<=0.f) {
                p.x=rf(0,W); p.y=H+10.f;
                p.vx=rf(-8,8); p.vy=rf(-20,-4);
                float l=rf(1.5f,6.f); p.life=l; p.maxLife=l;
            }
        }
    }

    // Update drips
    if (g_splash.titleBaselineY == 0.f)
        g_splash.titleBaselineY = (H-260.f)*0.5f - H*0.06f + 260.f - 4.f;
    for (auto& d : g_splash.drips) {
        d.headY += d.speed*dtSeconds;
        if (!d.tailFalling && (d.headY-d.tailY)>d.maxLen) {
            d.tailFalling=true; d.tailFallY=d.tailY;
        }
        if (d.tailFalling) d.tailY += d.speed*0.92f*dtSeconds;
    }
    g_splash.drips.erase(std::remove_if(g_splash.drips.begin(),g_splash.drips.end(),
        [&](const WasmSplashState::Drip& d) -> bool { return d.tailY>H+40.f; }),g_splash.drips.end());
    g_splash.dripSpawnTimer += dtSeconds;
    if (g_splash.dripSpawnTimer >= g_splash.dripSpawnInterval && (int)g_splash.drips.size()<10) {
        g_splash.dripSpawnTimer = 0.f;
        g_splash.dripSpawnInterval = 0.25f+(rand()%60)/100.f;
        Vector2 zsz2 = MeasureTextEx(g_bigFont,"Zom",260.f,2.f);
        float titleX2 = (W-(zsz2.x+MeasureTextEx(g_bigFont,"Chess",260.f,2.f).x))*0.5f;
        WasmSplashState::Drip d;
        d.x = titleX2+8.f+(rand()%(int)(zsz2.x-16.f));
        d.tailY = g_splash.titleBaselineY;
        d.headY = d.tailY+2.f;
        d.speed = 32.f+(rand()%38);
        d.maxLen = 28.f+(rand()%55);
        d.tailFalling=false; d.tailFallY=d.tailY;
        g_splash.drips.push_back(d);
    }

    BeginDrawing();
    ClearBackground((Color){8,8,10,255});

    // Chessboard
    {
        const int COLS=14;
        float cellSz=(float)W/COLS;
        int ROWS=(int)ceilf((float)H/cellSz)+2;
        float startY=-fmodf(g_splash.elapsed*14.f,cellSz*2.f);
        for(int r=0;r<ROWS;++r) for(int c=0;c<COLS;++c) {
            bool dark=((r+c)%2==0);
            Color cc=dark?(Color){14,12,17,a}:(Color){28,25,34,a};
            DrawRectangle((int)(c*cellSz),(int)(startY+r*cellSz),(int)(cellSz+1.f),(int)(cellSz+1.f),cc);
        }
        DrawRectangleGradientV(0,0,W,H,(Color){0,0,0,120},(Color){0,0,0,70});
    }

    // Particles
    for (const auto& p : g_splash.parts) {
        float ratio=p.life/p.maxLife;
        DrawCircleV({p.x,p.y},p.radius,(Color){p.r,p.g,p.b,(unsigned char)(ratio*180.f*alpha)});
    }

    // Title — uses g_bigFont (260px atlas) for crisp rendering
    {
        const float ts=260.f, sp=2.f;
        float pz=0.92f+0.08f*sinf(g_splash.elapsed*2.6f);
        float pc=0.94f+0.06f*sinf(g_splash.elapsed*3.1f+1.f);
        Vector2 zsz=MeasureTextEx(g_bigFont,"Zom",ts,sp);
        Vector2 csz=MeasureTextEx(g_bigFont,"Chess",ts,sp);
        float totalW=zsz.x+csz.x;
        float titleX=(W-totalW)*0.5f;
        float titleY=(H-ts)*0.5f-H*0.06f;

        // Outline
        const int STR=5;
        int offs[8][2]={{-STR,0},{STR,0},{0,-STR},{0,STR},{-STR,-STR},{STR,-STR},{-STR,STR},{STR,STR}};
        for (auto& o:offs) {
            DrawTextEx(g_bigFont,"Zom",{titleX+o[0],titleY+o[1]},ts,sp,(Color){0,0,0,a});
            DrawTextEx(g_bigFont,"Chess",{titleX+zsz.x+o[0],titleY+o[1]},ts,sp,(Color){0,0,0,a});
        }
        // Glow
        float gp=0.7f+0.3f*sinf(g_splash.elapsed*2.6f);
        float gp2=0.7f+0.3f*sinf(g_splash.elapsed*3.1f+1.f);
        for(int g2=10;g2>=2;g2-=2){
            unsigned char ga=(unsigned char)(gp*alpha*(5+g2*1.8f));
            unsigned char gb=(unsigned char)(gp2*alpha*(5+g2*1.8f));
            DrawTextEx(g_bigFont,"Zom",{titleX-g2*0.5f,titleY},ts,sp,(Color){255,20,20,ga});
            DrawTextEx(g_bigFont,"Zom",{titleX+g2*0.5f,titleY},ts,sp,(Color){255,20,20,ga});
            DrawTextEx(g_bigFont,"Chess",{titleX+zsz.x-g2*0.5f,titleY},ts,sp,(Color){255,210,60,gb});
            DrawTextEx(g_bigFont,"Chess",{titleX+zsz.x+g2*0.5f,titleY},ts,sp,(Color){255,210,60,gb});
        }
        // Fill
        DrawTextEx(g_bigFont,"Zom",{titleX,titleY},ts,sp,
            (Color){255,(unsigned char)(28*pz),(unsigned char)(28*pz),a});
        DrawTextEx(g_bigFont,"Chess",{titleX+zsz.x,titleY},ts,sp,
            (Color){(unsigned char)(255*pc),(unsigned char)(245*pc),(unsigned char)(195*pc),a});

        // Blood drips
        for (const auto& d : g_splash.drips) {
            float trailLen=d.headY-d.tailY;
            if(trailLen<=0.f) continue;
            int steps=(int)trailLen;
            for(int s=0;s<steps;++s){
                float t=(float)s/(steps>1?steps-1:1);
                float w=4.f-t*3.f;
                float opT=t<0.15f?t/0.15f:1.f;
                float opB=t>0.85f?(1.f-t)/0.15f:1.f;
                DrawRectangle((int)(d.x-w*0.5f),(int)(d.tailY+s),(int)(w+0.5f),2,
                    (Color){200,8,8,(unsigned char)(alpha*opT*opB*220)});
            }
            float bR=4.5f-(trailLen/d.maxLen)*1.5f; if(bR<2.f)bR=2.f;
            DrawCircle((int)d.x,(int)d.headY,bR,(Color){210,10,10,(unsigned char)(alpha*230)});
        }
    }

    // Claw scratch animation (appears at half-duration, right side mid-height)
    {
        const float CLAW_START = DURATION * 0.5f;
        if (g_splash.elapsed >= CLAW_START) {
            float claw_t = g_splash.elapsed - CLAW_START;
            const float AX=W*0.875f, AY=H*0.52f;
            const float ANGLE=2.05f, SCRATCH_LEN=H*0.22f;
            float sdx=cosf(ANGLE)*SCRATCH_LEN, sdy=sinf(ANGLE)*SCRATCH_LEN;
            float perp_dx=-sinf(ANGLE), perp_dy=cosf(ANGLE);
            const float SPACING=22.f; const int N_CLAWS=4;
            const float DRAW_DUR=0.10f; const float MAX_WIDTH=7.f;
            for(int ci=0;ci<N_CLAWS;++ci){
                float offset=SPACING*(ci-(N_CLAWS-1)*0.5f);
                float sx=AX+perp_dx*offset, sy=AY+perp_dy*offset;
                float ex=sx+sdx, ey=sy+sdy;
                float draw_t=claw_t; if(draw_t<=0.f) continue;
                float vis=draw_t/DRAW_DUR; if(vis>1.f)vis=1.f;
                unsigned char scratch_a=(unsigned char)(alpha*215);
                const int N_SLICES=60;
                int visible_slices=(int)(N_SLICES*vis);
                for(int si=0;si<visible_slices;++si){
                    float tm=((float)si+0.5f)/N_SLICES;
                    float w2=MAX_WIDTH*sinf(3.1415926f*tm);
                    float px2=sx+(ex-sx)*tm, py2=sy+(ey-sy)*tm;
                    float nx=perp_dx*w2, ny=perp_dy*w2;
                    DrawLineEx({px2-nx,py2-ny},{px2+nx,py2+ny},2.f,
                        (Color){210,25,25,scratch_a});
                }
                // Blood drip from centre
                if(vis>=1.f){
                    float drip_t=draw_t-DRAW_DUR-ci*0.15f;
                    if(drip_t>0.f){
                        float ox=(sx+ex)*0.5f, oy=(sy+ey)*0.5f;
                        float head_y=oy+drip_t*50.f;
                        float tail_y=oy;
                        float trail=head_y-tail_y;
                        if(trail>55.f){tail_y=head_y-55.f;trail=55.f;}
                        int steps=(int)trail;
                        for(int s=0;s<steps;++s){
                            float t=(float)s/(steps>1?steps-1:1);
                            float sw=4.f-t*3.f;
                            float opT=t<0.12f?t/0.12f:1.f;
                            float opB=t>0.85f?(1.f-t)/0.15f:1.f;
                            DrawRectangle((int)(ox-sw*0.5f),(int)(tail_y+s),(int)(sw+0.5f),2,
                                (Color){200,8,8,(unsigned char)(alpha*opT*opB*210)});
                        }
                        float bR=4.f-(trail/55.f)*2.f; if(bR<1.5f)bR=1.5f;
                        DrawCircle((int)ox,(int)head_y,bR,(Color){210,10,10,(unsigned char)(alpha*225)});
                    }
                }
            }
        }
    }

    // Tagline
    {
        const char* tag="EVERY WRONG MOVE LEADS YOU TO DEATH";
        float tagY=(H-260.f)*0.5f-H*0.06f+260.f+22.f;
        float flicker=0.82f+0.18f*sinf(g_splash.elapsed*1.9f);
        Vector2 tsz2=MeasureTextEx(gameFont,tag,26.f,3.2f);
        float tagX=(W-tsz2.x)*0.5f;
        DrawTextEx(gameFont,tag,{tagX-2.f,tagY+1.f},26.f,3.2f,
            (Color){180,0,0,(unsigned char)(a*0.35f*flicker)});
        DrawTextEx(gameFont,tag,{tagX,tagY},26.f,3.2f,
            (Color){215,210,200,(unsigned char)(a*flicker)});
    }

    // Press any key
    {
        float blink=0.45f+0.55f*sinf(g_splash.elapsed*3.8f);
        const char* prompt="Press any key or click to continue...";
        Vector2 psz=MeasureTextEx(gameFont,prompt,20.f,1.2f);
        DrawTextEx(gameFont,prompt,{(W-psz.x)*0.5f,H*0.885f},20.f,1.2f,
            (Color){155,155,160,(unsigned char)(blink*alpha*220)});
    }

    // Scanlines
    { unsigned char sl_a=(unsigned char)(alpha*22);
      for(int y2=0;y2<H;y2+=3) DrawRectangle(0,y2,W,1,(Color){0,0,0,sl_a}); }

    EndDrawing();
    if (state.current_scene != GameScene::Splash) {
        if (g_bigFont.texture.id != gameFont.texture.id) UnloadFont(g_bigFont);
        g_bigFont = gameFont;
    }
}
#endif
