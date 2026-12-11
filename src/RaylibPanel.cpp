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

void RaylibApp::renderPanel() {
    const Color ink{220,222,204,255}, muted{145,153,130,255}, olive{158,174,113,255};
    const Color amber{192,154,91,255}, rust{182,99,77,255}, line{67,78,59,255};
    bool modal=showHistory||showGuide||showConfirmReturnHub||showConfirmExitGame||state.game_over||state.game_won;
#ifndef __EMSCRIPTEN__
    modal=modal||saveBrowser.is_open;
#endif
    const bool click=mouseClicked&&!modal;
    DrawRectangleRec({panelX-10,boardOffset-10,panelW+20,VIEW_CELLS*cellSize+20},Color{25,31,27,255});
    DrawRectangleLinesEx({panelX-10,boardOffset-10,panelW+20,VIEW_CELLS*cellSize+20},1,line);
    DrawRectangle(int(panelX-10),int(boardOffset-10),int(panelW+20),3,olive);
    auto section=[&](const char* label,float x,float y,float w){
        DrawText(label,int(x),int(y),16,muted);
        float tw=MeasureText(label,16);
        if(w>tw+12)DrawLine(int(x+tw+10),int(y+7),int(x+w),int(y+7),line);
    };
    auto button=[&](Rectangle r,const char* label,Color accent,bool disabled=false,bool active=false,int sprite=-1){
        bool hover=!disabled&&!modal&&CheckCollisionPointRec(mouse,r);
        Color fill=disabled?Color{29,33,30,255}:active?Color{77,66,40,255}:hover?Color{59,69,47,255}:Color{34,42,34,255};
        DrawRectangleRec(r,fill);
        DrawRectangleLinesEx(r,1,disabled?Color{48,54,46,255}:active||hover?accent:line);
        DrawRectangle(int(r.x),int(r.y),3,int(r.height),disabled?Color{58,63,55,255}:accent);
        Rectangle textBox=r;
        if(sprite>=0){
            boardArt.draw(static_cast<art::Sprite>(sprite),{r.x+7,r.y+(r.height-32)/2,32,32},0,disabled?Color{125,125,125,255}:WHITE);
            textBox.x+=42;textBox.width-=42;
        }
        int fs=18;while(fs>12&&MeasureText(label,fs)>textBox.width-8)--fs;
        drawCenteredText(label,textBox,fs,disabled?Color{115,122,108,255}:ink);
    };
    auto stat=[&](float x,float w,const char* label,const char* value,Color accent){
        DrawRectangleRec({x,boardOffset-2,w,62},Color{20,26,22,255});
        DrawRectangle(int(x),int(boardOffset-2),3,62,accent);
        DrawText(label,int(x+9),int(boardOffset+3),15,muted);
        DrawText(value,int(x+9),int(boardOffset+23),30,accent);
    };
    stat(panelX,220,"TURN",TextFormat("%d / %d",state.current_turn,state.turn_limit),ink);
    stat(panelX+230,220,"HEALTH",TextFormat("%d HP",state.human.hp),Color{230,115,100,255});
    stat(panelX+460,260,"STAMINA",TextFormat("%d ST",state.human.stamina),olive);
    constexpr float checkFont=15, checkSize=16, checkGap=14;
    auto checkWidth=[&](const char* label){
        auto text=localization::translate(label,state.use_vietnamese);
        return checkSize+5+MeasureTextEx(gameFont,text.c_str(),checkFont,1).x;
    };
    auto compactCheck=[&](float x,bool checked,const char* label){
        const float y=boardOffset+586;
        Rectangle r={x,y,checkSize,checkSize};
        DrawRectangleRec(r,Color{20,26,22,255});DrawRectangleLinesEx(r,1,line);
        if(checked){DrawLineEx({x+3,y+8},{x+7,y+12},2,olive);DrawLineEx({x+7,y+12},{x+13,y+3},2,olive);}
        DrawText(label,x+checkSize+5,y,checkFont,ink);
        return click&&CheckCollisionPointRec(mouse,{x,y-2,checkWidth(label),checkSize+4});
    };
    float sx=panelX+panelW-checkWidth("SFX");
    float mx=sx-checkGap-checkWidth("Music");
    float cx=mx-checkGap-checkWidth("Contrast");
    bool contrastClick=compactCheck(cx,boardArt.name()=="contrast","Contrast");
    bool musicClick=compactCheck(mx,state.music_enabled,"Music");
    bool sfxClick=compactCheck(sx,state.sfx_enabled,"SFX");
    if(contrastClick)paletteTogglePending=true;
    if(musicClick){state.music_enabled=!state.music_enabled;if(state.music_enabled)AudioManager::getInstance().playMusic("battle");else AudioManager::getInstance().stopMusic();}
    if(sfxClick){state.sfx_enabled=!state.sfx_enabled;state.setSfxEnabled(state.sfx_enabled);}
    auto weatherIcon=[](const std::string& name){
        using S=art::Sprite;
        if(name=="Clear skies")return S::WeatherClear;
        if(name=="Windstorm")return S::WeatherWind;
        if(name=="Heavy rain")return S::WeatherRain;
        if(name=="Dark clouds")return S::WeatherCloud;
        if(name=="Lightning")return S::WeatherLightning;
        if(name=="Heatwave")return S::WeatherHeat;
        if(name=="Blizzard")return S::WeatherSnow;
        return S::WeatherUnknown;
    };
    auto weatherCard=[&](float x,float w,const char* label,const std::string& name,const std::string& value,Color accent){
        float y=boardOffset+68;
        DrawRectangleRec({x,y,w,38},Color{20,26,22,255});
        DrawRectangleLinesEx({x,y,w,38},1,line);
        boardArt.draw(weatherIcon(name),{x+5,y+3,32,32});
        float tx=x+44;
        DrawText(label,int(tx),int(y+2),12,muted);
        int fs=22;while(fs>14&&MeasureText(value.c_str(),fs)>w-50)--fs;
        DrawText(value.c_str(),int(tx),int(y+15),fs,accent);
    };
    const std::string current=state.last_environment_event;
    const std::string forecast=state.forecast_weather<0?"Unavailable":state.forecast_name();
    const std::string forecastValue=!state.active_config.enable_environment?"Disabled":state.forecast_weather<0?"Resolving":forecast+" ("+std::to_string(state.forecast_confidence())+"%)";
    weatherCard(panelX,350,"Current weather:",current,current,Color{180,220,235,255});
    weatherCard(panelX+360,360,"Forecast:",forecast,forecastValue,Color{220,200,140,255});
    bool humanTurnUI=state.phase==TurnPhase::HumanTurn&&!state.game_over&&!state.game_won;
    button(endTurnBtn,"END TURN",olive,!humanTurnUI,humanTurnUI);
    button(guideBtn,"GUIDE",muted);
    button(returnHubTopBtn,"Return Hub",rust);
    button(snapshotBtn,"Export .zom",olive,!state.can_export_snapshot());
    section("01 / ACTIONS",panelX,boardOffset+166,panelW);
    bool humanTurnNow = (state.bait_flights.empty() && state.phase == TurnPhase::HumanTurn && !state.game_over && !state.game_won && !state.human.is_paralyzed);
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

    auto action=[&](Rectangle r,const char* label,InputMode mode,bool disabled,art::Sprite sprite){
        bool selected=state.input_mode==mode;
        button(r,label,selected?amber:olive,disabled,selected,int(sprite));
    };
    action(moveBtn,"Move",InputMode::MoveMode,moveDisabled,art::Sprite::Move);
    action(knifeBtn,"Knife",InputMode::TargetKnife,knifeDisabled,art::Sprite::Knife);
    button(icePickBtn,TextFormat("Ice Pick [-%d ST]",icePickCost),olive,icePickDisabled,false,int(art::Sprite::IcePick));
    action(pistolBtn,TextFormat("Pistol (%d)",state.human.pistol_ammo),InputMode::TargetPistol,pistolDisabled,art::Sprite::Pistol);
    action(shotgunBtn,TextFormat("Shotgun (%d)",state.human.shotgun_ammo),InputMode::TargetShotgun,shotgunDisabled,art::Sprite::Shotgun);
    action(warpBoltBtn,TextFormat("Warp Bolt (%d)",state.human.warp_ammo),InputMode::TargetWarpBolt,warpBoltDisabled,art::Sprite::Warp);
    action(grenadeBtn,TextFormat("Grenade (%d)",state.human.grenades),InputMode::TargetGrenade,grenadeDisabled,art::Sprite::Grenade);
    action(molotovBtn,TextFormat("Molotov (%d)",state.human.molotovs),InputMode::TargetMolotov,molotovDisabled,art::Sprite::Molotov);
    action(mineBtn,TextFormat("Mine (%d)",state.human.mines),InputMode::TargetMine,mineDisabled,art::Sprite::Mine);
    button(baitBtn,TextFormat("Bait (%d)",state.human.bait),state.input_mode==InputMode::TargetBait?amber:olive,!humanTurnNow||state.human.bait<=0||insufficient(InputMode::TargetBait),state.input_mode==InputMode::TargetBait,int(art::Sprite::Bait));
    int cooldown=std::max(0,GameConstants::Weapons::AIRSTRIKE_COOLDOWN-state.current_turn+state.airstrike_turn);
    button(airstrikeBtn,state.airstrike_boundary>=0?"Airstrike: pending":cooldown>0?TextFormat("Airstrike (%d)",cooldown):"Airstrike [-1 ST]",olive,!humanTurnNow||cooldown>0||state.airstrike_boundary>=0||state.human.stamina<1,false,int(art::Sprite::Airstrike));
    button(reflexBtn,state.reflex_enabled?"Reflex: ON":"Reflex: OFF",state.reflex_enabled?olive:muted,false,state.reflex_enabled,int(art::Sprite::Reflex));
    // ── Two-column section: Zombies (left) | Terrain + Status (right) ──
    float sectionY = boardOffset + 370;
    float colLeftW = panelW * 0.49f; // wide enough for 10 zombies per row
    float colRightX = panelX + colLeftW + 20.0f;
    float colRightW = panelW - colLeftW - 20.0f;

    // Left column: zombie type legend with live counts (replaces the scrollable #index list)
    int aliveCount = 0;
    for (const auto& z : state.zombies) if (z->hp > 0) aliveCount++;
    section(TextFormat("02 / ZOMBIES: %d",aliveCount),panelX,sectionY,colLeftW);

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
        float itemW = colLeftW / 2.0f;
        float ly = sectionY + 29;
        for (int i = 0; i < 6; ++i) {
            float lx = panelX + (i % 2) * itemW;
            float ry = ly + (i / 2) * 29.0f;
            boardArt.draw(art::zombie(static_cast<ZombieType>(i)),{lx-1,ry-5,25,25});
            drawCenteredText(TextFormat("%s: %d", rows[i].label, rows[i].count),{lx+25,ry-5,itemW-27,25},15,ink);
        }
    }

    // Right column: Terrain + Status legend, 3-per-row grid (matches original layout)
    section("03 / TERRAIN",colRightX,sectionY,colRightW);
    {
        float tX = colRightX;
        float tY = sectionY + 29;
        float itemW = colRightW / 3.0f;
        auto drawTerrainItem = [&](const char* label, Terrain t) {
            boardArt.tile(t,{tX,tY,21,21},0,0,0);
            DrawText(label, (int)tX + 25, (int)(tY + 2), 15, ink);
            tX += itemW;
        };
        drawTerrainItem("Dirt", Terrain::Dirt);
        drawTerrainItem("Wall", Terrain::Wall);
        drawTerrainItem("Water", Terrain::Water);
        tX = colRightX; tY += 32;
        drawTerrainItem("Grass", Terrain::Forest);
        drawTerrainItem("Ice", Terrain::Ice);
        drawTerrainItem("Fire", Terrain::Fire);
    }
    section("STATUS",colRightX,sectionY+86,colRightW);
    {
        float itemW = colRightW / 3.0f;
        const char* labels[]={"B Burned","F Frozen","P Paralyzed"};
        art::Sprite icons[]={art::Sprite::Burned,art::Sprite::Frozen,art::Sprite::Paralyzed};
        for(int j=0;j<3;++j){float x=colRightX+j*itemW;boardArt.draw(icons[j],{x,sectionY+105,24,24});DrawText(labels[j],int(x+26),int(sectionY+109),14,ink);}
    }

    int dead=0;for(auto& z:state.zombies)if(z->hp<=0)++dead;
    if(summaryTurn==0||state.current_turn<summaryTurn){summaryTurn=state.current_turn;baselineHP=state.human.hp;baselineKills=dead;summaryHP=summaryKills=summaryLoot=0;summaryWeather.clear();}
    if(state.current_turn>summaryTurn&&state.phase==TurnPhase::HumanTurn){
        summaryHP=state.human.hp-baselineHP;summaryKills=dead-baselineKills;summaryLoot=0;
        for(auto& l:state.logs)if(l.turn==summaryTurn&&l.text.find("[LOOT]")!=std::string::npos)++summaryLoot;
        summaryWeather=state.last_environment_event;summaryTurn=state.current_turn;baselineHP=state.human.hp;baselineKills=dead;
    }
    float y=sectionY+135;
    section("04 / LAST TURN SUMMARY",panelX,y,panelW-180);
    button(historyBtn,"Battle History",olive);
    if(summaryWeather.empty())DrawText("Complete a turn to see its summary.",panelX,y+39,18,muted);
    else{
        DrawText(TextFormat("Health: %+d HP",summaryHP),panelX,y+39,22,summaryHP<0?rust:olive);
        DrawText(TextFormat("Eliminated: %d",summaryKills),panelX+220,y+39,22,ink);
        DrawText(TextFormat("Loot pickups: %d",summaryLoot),panelX+440,y+39,22,amber);
        DrawText(TextFormat("Weather: %s",summaryWeather.c_str()),panelX,y+70,18,ink);
    }
}
void RaylibApp::renderHistory(){
    const Color ink{220,222,204,255}, olive{158,174,113,255}, line{67,78,59,255};
    Rectangle p={220,40,960,574};
    DrawRectangle(0,0,GetScreenWidth(),GetScreenHeight(),Color{0,0,0,180});
    DrawRectangleRec(p,Color{25,31,27,255});DrawRectangleLinesEx(p,2,line);DrawRectangle(220,40,960,3,olive);
    DrawText("BATTLE HISTORY",240,58,24,ink);
    const char* names[]={"All","Loot","Weather","Combat"};
    for(int j=0;j<4;++j){Rectangle r={240.f+j*125,96,115,32};DrawRectangleRec(r,historyFilter==j?Color{59,69,47,255}:Color{34,42,34,255});DrawRectangleLinesEx(r,1,line);drawCenteredText(names[j],r,15,ink);if(mouseClicked&&CheckCollisionPointRec(mouse,r)){historyFilter=j;historyScroll=0;}}
    Rectangle close={1020,56,140,34};DrawRectangleRec(close,Color{59,69,47,255});drawCenteredText("Close",close,16,ink);
    if(mouseClicked&&CheckCollisionPointRec(mouse,close)){showHistory=false;mouseClicked=false;return;}
    std::vector<const LogLine*> entries;
    for(auto& l:state.logs){bool loot=l.text.find("[LOOT]")!=std::string::npos;bool weather=l.text.find("[WEATHER]")!=std::string::npos||l.text.find("[ENV]")!=std::string::npos; if(historyFilter==0||(historyFilter==1&&loot)||(historyFilter==2&&weather)||(historyFilter==3&&!loot&&!weather))entries.push_back(&l);}
    Rectangle area={240,142,920,450};DrawRectangleRec(area,Color{20,26,22,255});
    float maxScroll=std::max(0.f,float(entries.size())*23-area.height);
    if(CheckCollisionPointRec(mouse,area))historyScroll-=GetMouseWheelMove()*69;
    historyScroll=std::clamp(historyScroll,0.f,maxScroll);
    BeginScissorMode(area.x,area.y,area.width,area.height);
    float y=area.y-historyScroll;
    for(auto* l:entries){if(y>=area.y-23&&y<area.y+area.height){DrawText(TextFormat("T%03d",l->turn),area.x+8,y+3,15,olive);DrawText(l->text.c_str(),area.x+70,y+3,15,ink);}y+=23;}
    EndScissorMode();
}
