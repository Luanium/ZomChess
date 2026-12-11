#include "Localization.h"
#include "RaylibApp.h"
#include "RaylibAudioManagerReal.h"
#include <sstream>

namespace {
constexpr Rectangle retry{658,575,156,34};
constexpr Rectangle leave{824,575,156,34};
constexpr Rectangle next{1100,575,263,34};
constexpr Rectangle card{650,397,720,223};
}

void RaylibApp::beginTutorial(){
    summaryTurn=0;showHistory=false;training.start(state,survivalMode);
    survivalMode=false;showGuide=false;showConfirmReturnHub=false;
    endMusicPlayed=false;suppressNextClick=true;
    centerViewOnHuman();
    if(state.music_enabled)AudioManager::getInstance().playMusic("battle");
}
void RaylibApp::loadTutorial(tutorial::Lesson lesson){
    summaryTurn=0;showHistory=false;training.load(state,lesson);
    showGuide=false;showConfirmReturnHub=false;
    endMusicPlayed=false;suppressNextClick=true;
    centerViewOnHuman();
}
void RaylibApp::exitTutorial(){
    survivalMode=training.savedSurvival;
    training.stop(state);
    showGuide=false;showConfirmReturnHub=false;endMusicPlayed=false;suppressNextClick=true;
    if(state.music_enabled)AudioManager::getInstance().playMusic("menu");
}
bool RaylibApp::handleTutorialInput(){
    if(showGuide||showConfirmExitGame||showConfirmReturnHub)return false;
    if(mouseClicked){
        if(CheckCollisionPointRec(mouse,retry)){loadTutorial(training.lesson);return true;}
        if(CheckCollisionPointRec(mouse,leave)||CheckCollisionPointRec(mouse,returnHubTopBtn)){exitTutorial();return true;}
        if(CheckCollisionPointRec(mouse,next)){
            if(training.complete){
                if(training.lesson==tutorial::Lesson::Finish)exitTutorial();
                else loadTutorial(static_cast<tutorial::Lesson>(static_cast<int>(training.lesson)+1));
            }
            return true;
        }
        if(CheckCollisionPointRec(mouse,card))return true;
    }
    // Completed lessons keep their board visible until Next or Retry.
    return training.complete;
}
void RaylibApp::renderTutorialBoard(){
    using tutorial::Lesson;
    const auto& palette=boardArt.palette();
    if(training.lesson==Lesson::Scent){
        state.scent_field.refresh(state.grid,state.width,state.height,state.human.pos);
        BeginScissorMode(int(boardOffset),int(boardOffset),int(VIEW_CELLS*cellSize),int(VIEW_CELLS*cellSize));
        for(int lx=0;lx<VIEW_CELLS;++lx)for(int ly=0;ly<VIEW_CELLS;++ly){
            int x=viewX+lx,y=viewY+ly;
            if(x<0||y<0||x>=state.width||y>=state.height||state.grid[x][y]==Terrain::Wall)continue;
            double v=state.scent_field.at({x,y});
            float a=float(std::clamp((std::log10(std::max(v,1e-12))+6)/6,0.,1.));
            if(a>0)DrawRectangleRec({boardOffset+lx*cellSize+1,boardOffset+ly*cellSize+1,cellSize-4,cellSize-4},
                                     Color{240,186,67,static_cast<unsigned char>(a*80)});
        }
        EndScissorMode();
    }
    Position target{-1,-1};
    if(training.lesson==Lesson::Move||training.lesson==Lesson::Loot||training.lesson==Lesson::Knife)target={6,7};
    if(training.lesson==Lesson::Guns||training.lesson==Lesson::Warp)target={state.human.pos.x+1,state.human.pos.y};
    if(training.lesson==Lesson::Ice&&!state.human.is_frozen)target={6,7};
    if(training.lesson==Lesson::IceSlide)target=state.human.pos==Position{6,7}?Position{5,7}:Position{6,7};
    if(!training.complete&&target.x>=viewX&&target.y>=viewY&&target.x<viewX+VIEW_CELLS&&target.y<viewY+VIEW_CELLS)
        boardArt.corners({boardOffset+(target.x-viewX)*cellSize,boardOffset+(target.y-viewY)*cellSize,cellSize-2,cellSize-2},palette.gold,10);
}
void RaylibApp::renderTutorial(){
    using tutorial::Lesson;
    const auto& i=tutorial::info(training.lesson);
    const auto& p=boardArt.palette();
    DrawRectangleRec(card,Color{25,31,27,255});DrawRectangleLinesEx(card,1,p.accent);
    DrawText(i.title,card.x+12,card.y+8,19,p.accent);
    DrawText(TextFormat("%d / %d",int(training.lesson)+1,int(Lesson::Count)),card.x+630,card.y+8,15,p.highlight);
    auto wrap=[&](const char* text,float y,Color color){
        std::istringstream words(localization::translate(text,state.use_vietnamese));std::string word,line;
        while(words>>word){
            const auto joined=line.empty()?word:line+" "+word;
            if(!line.empty()&&MeasureTextEx(gameFont,joined.c_str(),15,1).x>card.width-26){
                DrawText(line.c_str(),card.x+12,y,15,color);y+=19;line=word;
            }else line=joined;
        }
        if(!line.empty()){DrawText(line.c_str(),card.x+12,y,15,color);y+=19;}
        return y;
    };
    float y=wrap(i.briefing,card.y+36,RAYWHITE)+3;
    y=wrap(training.complete?"OBJECTIVE COMPLETE":state.game_over?"FAILED - Retry this lesson.":i.objective,y,training.complete?p.accent:p.gold)+3;
    y=wrap(i.hint,y,Color{188,198,210,255});
    if(y<=card.y+147 && !state.logs.empty()){
        BeginScissorMode(int(card.x+12),int(card.y+151),int(card.width-24),19);
        DrawText(state.logs.back().text.c_str(),card.x+12,card.y+151,13,Color{155,175,185,255});
        EndScissorMode();
    }
    // Action prompts highlight the relevant real control, not a fake tutorial control.
    Rectangle highlight{};
    if(!training.complete&&!state.game_over&&state.phase==TurnPhase::HumanTurn){
        switch(training.lesson){
            case Lesson::Move:case Lesson::Loot:case Lesson::IceSlide:highlight=moveBtn;break;
            case Lesson::Knife:highlight=knifeBtn;break;
            case Lesson::Guns:highlight=state.human.pistol_ammo==3?pistolBtn:shotgunBtn;break;
            case Lesson::Explosives:highlight=state.human.mines==2?mineBtn:state.human.grenades==2?grenadeBtn:state.human.molotovs==2?molotovBtn:endTurnBtn;break;
            case Lesson::Ice:highlight=state.human.is_frozen?icePickBtn:moveBtn;break;
            case Lesson::Warp:highlight=warpBoltBtn;break;
            case Lesson::Scent:case Lesson::Weather:highlight=endTurnBtn;break;
            case Lesson::Bait:highlight=baitBtn;break;
            case Lesson::Reflex:highlight=state.reflex_enabled?endTurnBtn:reflexBtn;break;
            case Lesson::Airstrike:highlight=state.airstrike_calls?endTurnBtn:airstrikeBtn;break;
            default:break;
        }
        if(highlight.width>0)DrawRectangleLinesEx(highlight,2,p.gold);
    }
    auto button=[&](Rectangle r,const char* label,Color c){DrawRectangleRec(r,c);drawCenteredText(label,r,15,WHITE);};
    button(retry,"Retry lesson",Color{68,77,91,255});
    button(leave,"Exit tutorial",Color{91,53,55,255});
    button(next,training.complete?(training.lesson==Lesson::Finish?"Finish / Return Hub":"Next lesson"):"Complete objective first",
        training.complete?Color{31,117,91,255}:Color{48,52,60,255});
}
