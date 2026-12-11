#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <set>
#include <sstream>

namespace {
Vector2 add(Vector2 a,Vector2 b,float k=1){return {a.x+b.x*k,a.y+b.y*k};}
Vector2 direction(Vector2 a,Vector2 b){
    float x=b.x-a.x,y=b.y-a.y,len=std::hypot(x,y);
    return len>0?Vector2{x/len,y/len}:Vector2{0,1};
}
Color fadeColor(Color c,float alpha){c.a=static_cast<unsigned char>(std::clamp(alpha,0.f,1.f)*c.a);return c;}
void bladeStreak(Vector2 a,Vector2 b,Color color,float width){
    DrawLineEx(a,b,width,fadeColor(color,.32f));
    DrawLineEx(a,b,std::max(1.f,width*.35f),color);
}
}
void RaylibApp::renderEffects() {
    // Independent, low-opacity ambient pass. No timer or input ownership.
    const auto weather=state.ambient_weather;
    const float dim=VIEW_CELLS*cellSize,t=float(GetTime());
    const unsigned char ambient=GameConstants::Presentation::AMBIENT_ALPHA;
    if(weather!=FXType::None){
        BeginScissorMode(int(boardOffset),int(boardOffset),int(dim),int(dim));
        if(weather==FXType::Rain){
            for(int i=0;i<GameConstants::Presentation::AMBIENT_RAIN_DROPS;++i){
                float x=boardOffset+fmodf(i*47.f+t*320.f,dim);
                float y=boardOffset+fmodf(i*73.f+t*480.f,dim);
                DrawLineEx({x,y},{x-8,y+18},1.5f,Color{110,170,255,ambient});
            }
        }else if(weather==FXType::Wind){
            for(int i=0;i<GameConstants::Presentation::AMBIENT_WIND_STREAKS;++i){
                float perp=fmodf(i*37.f,dim),sweep=fmodf(i*71.f+t*750.f,dim);
                float x=boardOffset+(state.ambient_wind_dx? (state.ambient_wind_dx>0?sweep:dim-sweep):perp);
                float y=boardOffset+(state.ambient_wind_dx?perp:(state.ambient_wind_dy>0?sweep:dim-sweep));
                DrawLineEx({x,y},{x+state.ambient_wind_dx*100.f,y+state.ambient_wind_dy*100.f},1.5f,Color{180,220,255,ambient});
            }
        }else if(weather==FXType::Heatwave){
            DrawRectangleRec({boardOffset,boardOffset,dim,dim},Color{255,220,100,static_cast<unsigned char>(18+9*sinf(t*4))});
            for(int i=0;i<16;++i){
                float y=boardOffset+fmodf(i*43.f-t*12.f+dim*1000,dim);
                float x=boardOffset+fmodf(i*79.f+t*5.f,dim);
                DrawLineEx({x,y},{x+20,y+3*sinf(t*3+i)},1,Color{255,200,100,ambient});
            }
        }else if(weather==FXType::Blizzard){
            DrawRectangleRec({boardOffset,boardOffset,dim,dim},Color{220,240,255,22});
            for(int i=0;i<GameConstants::Presentation::AMBIENT_SNOW_FLAKES;++i){
                float x=boardOffset+fmodf(i*53.7f,dim)+sinf(t*1.5f+i)*8;
                float y=boardOffset+fmodf(i*91.3f+t*(40.f+i%5*15.f),dim);
                DrawCircle(int(x),int(y),1.5f+(i%3)*.8f,Color{255,255,255,ambient});
            }
        }
        EndScissorMode();
    }

    if (state.active_fx.type != FXType::None) {
        float progress = state.active_fx.timer / state.active_fx.max_duration;
        unsigned char alpha = (unsigned char)(progress * 255);
        Vector2 viewShift = { (float)(viewX * cellSize), (float)(viewY * cellSize) };

        auto toScreen = [&](sf::Vector2f p) -> Vector2 {
            return { p.x - viewShift.x, p.y - viewShift.y };
        };

        if (state.active_fx.type == FXType::Pistol) {
            Vector2 s = toScreen(state.active_fx.start_p);
            Vector2 e = toScreen(state.active_fx.end_p);
            DrawLineEx(s,e,4.0f,Color{255,130,48,alpha});
            DrawLineEx(s,e,1.5f,Color{255,237,165,alpha});
            boardArt.burst(s,1-progress,boardArt.palette().gold,31,12);
            boardArt.burst(e,1-progress,boardArt.palette().blood,32,14);
        } else if (state.active_fx.type == FXType::Knife) {
            const Vector2 src=toScreen(state.active_fx.start_p),dst=toScreen(state.active_fx.end_p);
            const Vector2 dir=direction(src,dst),side{-dir.y,dir.x};
            const float t=art::elapsed(state.active_fx);
            if(t>=.18f&&t<.78f){
                const float advance=std::clamp((t-.18f)/.20f,0.f,1.f);
                const float fade=1-std::clamp((t-.38f)/.40f,0.f,1.f);
                const Vector2 tip=add(src,{dst.x-src.x,dst.y-src.y},advance);
                const Vector2 tail=add(tip,dir,-16);
                bladeStreak(tail,tip,fadeColor(boardArt.palette().highlight,fade),5);
                for(float off:{-4.f,4.f})
                    bladeStreak(add(tail,side,off),add(add(tip,dir,-4),side,off*.3f),fadeColor(boardArt.palette().metal,fade*.7f),2);
            }
            if(t>=.38f)boardArt.burst(dst,(t-.38f)/.62f,boardArt.palette().highlight,18,12);
        } else if (state.active_fx.type == FXType::GrenadeFly || state.active_fx.type == FXType::Molotov) {
            const bool molotov=state.active_fx.type==FXType::Molotov;
            const auto icon=molotov?art::Sprite::Molotov:art::Sprite::Grenade;
            const Vector2 src=toScreen(state.active_fx.start_p),dst=toScreen(state.active_fx.end_p);
            const Vector2 dir=direction(src,dst);
            const float t=art::elapsed(state.active_fx);
            const float arcHeight=std::clamp(std::hypot(dst.x-src.x,dst.y-src.y)*.18f,12.f,38.f);
            const auto flight=art::throwSample(t,arcHeight);
            if(flight.airborne){
                const Vector2 ground=add(src,{dst.x-src.x,dst.y-src.y},flight.travel);
                const Vector2 air{ground.x,ground.y-flight.height};
                DrawEllipse(int(ground.x),int(ground.y),7-flight.height/12,3,Color{8,10,16,130});
                // Three short-lived trail samples along the same parabola.
                for(int i=3;i>=1;--i){
                    const float u=std::max(0.f,flight.travel-i*.055f);
                    const Vector2 point=add(src,{dst.x-src.x,dst.y-src.y},u);
                    const float h=4*arcHeight*u*(1-u);
                    const Color c=molotov?boardArt.palette().flame:boardArt.palette().metal;
                    DrawRectangle(int(point.x-dir.x*2),int(point.y-h),2+i%2,3,fadeColor(c,.6f/i));
                }
                boardArt.draw(icon,{air.x-11,air.y-11,22,22},int(flight.travel*9),WHITE,flight.travel*540);
            }else if(t>=art::ThrowLanding){
                // Touchdown FX is purely visual; terrain has already been resolved.
                Color c=molotov?boardArt.palette().flame:boardArt.palette().gold;
                const int x=int((state.active_fx.end_p.x-boardOffset)/cellSize);
                const int y=int((state.active_fx.end_p.y-boardOffset)/cellSize);
                if(molotov&&x>=0&&x<state.width&&y>=0&&y<state.height&&state.grid[x][y]!=Terrain::Fire)
                    c=boardArt.palette().frost;
                boardArt.burst(dst,(t-art::ThrowLanding)/(1-art::ThrowLanding),c,46,12);
            }
        } else if (state.active_fx.type == FXType::Shotgun) {
            float intensity = sqrtf(progress);
            Color blastColor = (Color){255, 130, 30, (unsigned char)(intensity * 180)};
            for (const auto& p : state.active_fx.blast_cells) {
                int bx = p.x - viewX, by = p.y - viewY;
                if (bx < 0 || bx >= VIEW_CELLS || by < 0 || by >= VIEW_CELLS) continue;
                DrawRectangle((int)(bx * cellSize + boardOffset + 1), (int)(by * cellSize + boardOffset + 1),
                              (int)(cellSize - 2), (int)(cellSize - 2), blastColor);
                boardArt.burst({bx*cellSize+boardOffset+cellSize/2,by*cellSize+boardOffset+cellSize/2},1-progress,boardArt.palette().gold,art::visualHash(p.x,p.y,31),14);
            }
        } else if (state.active_fx.type == FXType::Explosion) {
            // Flickering/blinking effect: alternates between bright flash and dim
            float flash = 0.2f + 0.8f * std::abs(sinf(state.active_fx.timer * 35.0f));
            float intensity = progress * flash;
            Color blastColor = (Color){255, 50, 10, (unsigned char)(intensity * 240)};
            for (const auto& p : state.active_fx.blast_cells) {
                int bx = p.x - viewX, by = p.y - viewY;
                if (bx < 0 || bx >= VIEW_CELLS || by < 0 || by >= VIEW_CELLS) continue;
                DrawRectangle((int)(bx * cellSize + boardOffset + 1), (int)(by * cellSize + boardOffset + 1),
                              (int)(cellSize - 2), (int)(cellSize - 2), blastColor);
                boardArt.burst({bx*cellSize+boardOffset+cellSize/2,by*cellSize+boardOffset+cellSize/2},1-progress,boardArt.palette().flame,art::visualHash(p.x,p.y),16);
            }
        } else if (state.active_fx.type == FXType::Lightning) {
            for (const auto& p : state.active_fx.blast_cells) {
                int bx = p.x - viewX, by = p.y - viewY;
                if (bx < 0 || bx >= VIEW_CELLS || by < 0 || by >= VIEW_CELLS) continue;
                DrawRectangle((int)(bx * cellSize + boardOffset + 2), (int)(by * cellSize + boardOffset + 2),
                              (int)(cellSize - 4), (int)(cellSize - 4), (Color){80, 220, 255, (unsigned char)(progress * 130)});
            }
            // Draw all lightning bolts simultaneously
            for (size_t si = 0; si < state.active_fx.lightning_strikes.size(); ++si) {
                const Position& strike = state.active_fx.lightning_strikes[si];
                int clx = strike.x - viewX, cly = strike.y - viewY;
                if (clx < 0 || clx >= VIEW_CELLS || cly < 0 || cly >= VIEW_CELLS) continue;

                float targetX = clx * cellSize + boardOffset + cellSize / 2.0f;
                float targetY = cly * cellSize + boardOffset + cellSize / 2.0f;
                float startY = boardOffset;

                // Deterministic noise from the per-strike seed — shape never changes during the strike
                unsigned int seed = (si < state.active_fx.lightning_seeds.size())
                    ? (unsigned int)state.active_fx.lightning_seeds[si]
                    : (unsigned int)state.active_fx.lightning_seed;
                auto noiseAt = [&](int a, int b) -> float {
                    unsigned int h = seed * 2654435761u + a * 73856093u + b * 19349663u;
                    h = (h ^ (h >> 13)) * 1274126177u;
                    h ^= (h >> 16);
                    return ((float)(h % 1000) / 1000.0f) * 2.0f - 1.0f; // -1..1
                };

                // Fade: bright flash at strike start, fading out with progress
                unsigned char boltA = (unsigned char)(alpha);

                // Main zigzag trunk: sharp broken segments, fixed shape
                constexpr int segments = 6;
                std::array<Vector2, segments + 1> trunk{};
                trunk[0] = {targetX, startY};
                for (int i = 1; i < segments; ++i) {
                    float py = startY + (targetY - startY) * ((float)i / segments);
                    float maxDrift = 26.0f * (1.0f - (float)i / segments * 0.55f); // narrows toward strike
                    float nx = noiseAt(i, 0);
                    trunk[i] = {targetX + nx * maxDrift, py};
                }
                trunk[segments] = {targetX, targetY}; // exact sharp tip at cell center

                // Draw trunk: thick+branching near top, sharp thin near bottom
                for (size_t i = 0; i + 1 < trunk.size(); ++i) {
                    float segT = (float)i / (trunk.size() - 1);
                    float thickness = 8.0f * (1.0f - segT) + 1.2f;
                    DrawLineEx(trunk[i], trunk[i+1], thickness + 3.0f, (Color){255, 225, 80, (unsigned char)(boltA * 0.45f)});
                    DrawLineEx(trunk[i], trunk[i+1], thickness, (Color){255, 250, 190, boltA});
                }

                // Root-like branches near the top (first 2-3 segments only)
                int branchSegs = std::min(3, segments - 1);
                for (int i = 0; i < branchSegs; ++i) {
                    Vector2 base = trunk[i];
                    float by2 = base.y + (trunk[i+1].y - base.y) * 0.5f;
                    for (int side = -1; side <= 1; side += 2) {
                        float bn = noiseAt(i + 10, side);
                        float branchLen = 16.0f - i * 3.0f;
                        Vector2 tip = { base.x + side * (10.0f + std::abs(bn) * 14.0f), by2 + branchLen * 0.5f };
                        float bthick = 2.5f - i * 0.5f;
                        DrawLineEx(base, tip, bthick + 2.0f, (Color){255, 220, 70, (unsigned char)(boltA * 0.3f)});
                        DrawLineEx(base, tip, bthick, (Color){255, 245, 170, (unsigned char)(boltA * 0.8f)});
                    }
                }

                // Bright core flash at the exact strike point, strongest at start, fading with progress
                float flashIntensity = progress; // progress already goes 1 -> 0 over lifetime
                DrawCircle((int)targetX, (int)targetY, 5.0f, (Color){255, 255, 225, (unsigned char)(255 * flashIntensity)});
                DrawCircle((int)targetX, (int)targetY, 11.0f, (Color){255, 225, 90, (unsigned char)(140 * flashIntensity)});
            }
        } else if (state.active_fx.type == FXType::DarkCloud) {
            DrawRectangle((int)boardOffset, (int)boardOffset, (int)(VIEW_CELLS * cellSize), (int)(VIEW_CELLS * cellSize),
                          (Color){0, 0, 0, (unsigned char)((1.0f - progress) * 200)});
        } else if (state.active_fx.type == FXType::WarpBolt) {
            float t = 1.0f - progress; // 0 -> 1 over time

            const float FLY_END = 0.3f;
            const float DARK_PEAK = 0.5f;
            const float DARK_END = 0.7f;

            if (t < FLY_END) {
                // Phase 1: bullet flies from origin to dest
                float flyT = t / FLY_END;
                Vector2 s = { state.active_fx.start_p.x - viewX * cellSize, state.active_fx.start_p.y - viewY * cellSize };
                Vector2 e = { state.active_fx.end_p.x   - viewX * cellSize, state.active_fx.end_p.y   - viewY * cellSize };
                Vector2 pos = { s.x + (e.x - s.x) * flyT, s.y + (e.y - s.y) * flyT };
                boardArt.draw(art::Sprite::Warp,{pos.x-12,pos.y-12,24,24},int(t*9),WHITE,flyT*180);
                DrawCircle((int)pos.x, (int)pos.y, 10.0f, (Color){180, 80, 255, 100});
            } else {
                // Phase 2/3: both cells darken then brighten
                float blackness;
                if (t < DARK_PEAK) blackness = (t - FLY_END) / (DARK_PEAK - FLY_END);
                else if (t < DARK_END) blackness = 1.0f;
                else blackness = std::max(0.0f, 1.0f - (t - DARK_END) / (1.0f - DARK_END));

                for (const auto& p : state.active_fx.blast_cells) {
                    int bx = p.x - viewX, by = p.y - viewY;
                    if (bx < 0 || bx >= VIEW_CELLS || by < 0 || by >= VIEW_CELLS) continue;
                    unsigned char blackA = (unsigned char)(blackness * 255);
                    DrawRectangle((int)(bx * cellSize + boardOffset), (int)(by * cellSize + boardOffset),
                                  (int)(cellSize - 2), (int)(cellSize - 2), (Color){5, 0, 15, blackA});
                    float swirl = GetTime() * 6.0f + (p.x + p.y);
                    for (int i = 0; i < 4; ++i) {
                        float ang = swirl + i * (PI / 2.0f);
                        float r = 14.0f * blackness;
                        float px = bx * cellSize + boardOffset + cellSize/2.0f + cosf(ang) * r;
                        float py = by * cellSize + boardOffset + cellSize/2.0f + sinf(ang) * r;
                        DrawCircle((int)px, (int)py, 3.0f, (Color){150, 60, 255, blackA});
                    }
                }
            }
        }
    }

    // Melee hit graphics follow the actual attacker's vector, including diagonal scratches.
    for(const auto& fx:state.attack_animations){
        const float t=art::elapsed(fx);
        const int clx=fx.cx-viewX,cly=fx.cy-viewY;
        if(clx<0||clx>=VIEW_CELLS||cly<0||cly>=VIEW_CELLS)continue;
        if(t<.25f)continue;
        const Vector2 center{clx*cellSize+boardOffset+cellSize/2,cly*cellSize+boardOffset+cellSize/2};
        const Vector2 dir=direction({0,0},{float(fx.visual_direction.x),float(fx.visual_direction.y)});
        const Vector2 side{-dir.y,dir.x};
        const float age=std::clamp((t-.25f)/.75f,0.f,1.f);
        const auto color=fadeColor(fx.visual_damage>0?boardArt.palette().highlight:boardArt.palette().frost,1-age);
        if(fx.type==FXType::Bite){
            // Two opposing jaw-shaped flashes close on the point of contact.
            const float gap=9*(1-std::clamp(age*4,0.f,1.f))+2;
            for(float sign:{-1.f,1.f}){
                const Vector2 edge=add(center,side,sign*gap);
                bladeStreak(add(edge,dir,-7),add(edge,dir,4),color,4);
                bladeStreak(add(edge,dir,4),add(add(edge,dir,7),side,-sign*3),color,3);
            }
        }else if(fx.type==FXType::Scratch){
            for(int i=-1;i<=1;++i){
                const auto base=add(center,side,float(i*5));
                bladeStreak(add(base,dir,-12),add(add(base,dir,10),side,4),color,4);
            }
        }
        if(fx.visual_damage>0&&t>=.38f)
            boardArt.burst(center,(t-.38f)/.62f,boardArt.palette().blood,art::visualHash(fx.cx,fx.cy),12);
    }

    // Floating damage/heal numbers
    for (const auto& ft : state.floating_texts) {
        float progress = 1.0f - (ft.timer / ft.max_duration);
        unsigned char alpha = (unsigned char)((1.0f - progress) * 255);
        int flx = ft.pos.x - viewX, fly = ft.pos.y - viewY;
        if (flx < 0 || flx >= VIEW_CELLS || fly < 0 || fly >= VIEW_CELLS) continue;
        float cx = flx * cellSize + boardOffset + cellSize / 2.0f;
        float cy = fly * cellSize + boardOffset + cellSize / 2.0f;
        Color col = ft.amount > 0 ? (Color){50, 255, 50, alpha} : (Color){255, 50, 50, alpha};
        DrawText(TextFormat("%s%d", ft.amount > 0 ? "+" : "", ft.amount), (int)cx - 8, (int)(cy - 15 - progress * 25.0f), 16, col);
    }

    // ── Turn banner ("YOUR TURN" / custom text) ──
    if (state.turn_banner_fx.type != FXType::None) {
        float bannerCX = boardOffset + VIEW_CELLS * cellSize * 0.5f;
        float bannerCY = boardOffset + VIEW_CELLS * cellSize * 0.5f;
        std::string bannerStr = state.turn_banner_fx.banner_text.empty() ? "YOUR TURN" : state.turn_banner_fx.banner_text;
        float fontSize = state.turn_banner_fx.banner_text.empty() ? 56.0f : 36.0f;
        Vector2 sz = MeasureTextEx(gameFont, bannerStr.c_str(), fontSize, 1.0f);
        unsigned char a = 255;
        if (state.turn_banner_fx.banner_text.empty()) {
            float p = state.turn_banner_fx.timer / state.turn_banner_fx.max_duration;
            a = (unsigned char)(255 * p);
        }
        DrawTextEx(gameFont, bannerStr.c_str(), (Vector2){bannerCX - sz.x/2, bannerCY - sz.y/2}, fontSize, 1.0f, (Color){255, 245, 120, a});
    }

    // ── Multikill banner ──
    if (!state.multikill_banner.empty() && state.multikill_banner_timer > 0.0f) {
        float ratio = state.multikill_banner_timer / GameState::MULTIKILL_BANNER_DURATION;
        float fade = (ratio > 0.85f) ? (1.0f - ratio) / 0.15f
                   : (ratio < 0.25f) ? ratio / 0.25f
                   : 1.0f;
        unsigned char a = (unsigned char)(255 * fade);
        int k = state.pending_multikill_count;
        Color textCol;
        if      (k >= 9) textCol = (Color){255, 60, 255, a};
        else if (k >= 7) textCol = (Color){255, 80, 40, a};
        else if (k >= 5) textCol = (Color){255, 160, 20, a};
        else if (k >= 3) textCol = (Color){255, 240, 40, a};
        else             textCol = (Color){200, 255, 100, a};

        float bannerCX = boardOffset + VIEW_CELLS * cellSize * 0.5f;
        float bannerCY = boardOffset + VIEW_CELLS * cellSize * 0.5f - 22.0f;
        Vector2 sz = MeasureTextEx(gameFont, state.multikill_banner.c_str(), 44.0f, 1.0f);
        DrawTextEx(gameFont, state.multikill_banner.c_str(), (Vector2){bannerCX - sz.x/2 + 2, bannerCY - sz.y/2 + 2}, 44.0f, 1.0f, (Color){0, 0, 0, (unsigned char)(a * 0.6f)});
        DrawTextEx(gameFont, state.multikill_banner.c_str(), (Vector2){bannerCX - sz.x/2, bannerCY - sz.y/2}, 44.0f, 1.0f, textCol);

        std::string sub = TextFormat("%d kills in one action", k);
        Vector2 subSz = MeasureTextEx(gameFont, sub.c_str(), 18.0f, 1.0f);
        DrawTextEx(gameFont, sub.c_str(), (Vector2){bannerCX - subSz.x/2, bannerCY + 22 - subSz.y/2}, 18.0f, 1.0f, (Color){255, 210, 60, a});
    }
}
