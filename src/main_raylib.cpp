#include "RaylibApp.h"
#include "BalanceBot.h"
#include <string_view>

int main(int argc,char** argv) {
#ifndef __EMSCRIPTEN__
    if(argc>1&&std::string_view(argv[1])=="--bot")return runBalanceBot(argc,argv);
#endif
#ifdef __EMSCRIPTEN__
    static RaylibApp app;
#else
    RaylibApp app;
#endif
    app.run();
    return 0;
}
