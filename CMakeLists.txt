cmake_minimum_required(VERSION 3.22)
project(ZomChess LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Python3 REQUIRED COMPONENTS Interpreter)

set(ZOMCHESS_CORE_SOURCES
    src/GameState.cpp
    src/GameStateIO.cpp
    src/GameStateEnvironment.cpp
    src/GameStateCombat.cpp
    src/GameStateWeapons.cpp
    src/GameStateInput.cpp
    src/GameStateZombie.cpp
    src/Tutorial.cpp
    src/GameStateFrame.cpp
    src/GameStateWorld.cpp
    src/GameStateLoot.cpp
    src/CleverTactics.cpp
)
set(ZOMCHESS_FRONTEND_SOURCES
    src/main_raylib.cpp
    src/BalanceBot.cpp
    src/RaylibApp.cpp
    src/RaylibUiSupport.cpp
    src/RaylibSplash.cpp
    src/RaylibMainMenu.cpp
    src/RaylibMapEditor.cpp
    src/RaylibPlaying.cpp
    src/RaylibTutorial.cpp
    src/RaylibBoard.cpp
    src/art/BoardArt.cpp
    src/art/PixelStyle.cpp
    src/RaylibEffects.cpp
    src/RaylibPanel.cpp
    src/RaylibOverlays.cpp
    src/GameStateAudio.cpp
    src/RaylibAudioManager.cpp
)

# Canonical source assets are stored once. Generated C++ lives in the build
# tree, so normal builds neither dirty the repo nor require tracked hex dumps.
set(ASSET_DIR "${PROJECT_SOURCE_DIR}/assets")
set(GENERATED_DIR "${PROJECT_BINARY_DIR}/generated")
set(EMBED_SCRIPT "${PROJECT_SOURCE_DIR}/scripts/embed_assets.py")
set(EMBEDDED_SOURCE "${GENERATED_DIR}/EmbeddedAssets.cpp")
set(EMBEDDED_GUIDE "${GENERATED_DIR}/embedded/guide_txt.h")
add_custom_command(
    OUTPUT "${EMBEDDED_SOURCE}" "${EMBEDDED_GUIDE}"
    COMMAND "${Python3_EXECUTABLE}" "${EMBED_SCRIPT}"
        --assets "${ASSET_DIR}" --output "${GENERATED_DIR}"
    DEPENDS "${EMBED_SCRIPT}"
        "${ASSET_DIR}/music/menu_theme_fixed.ogg"
        "${ASSET_DIR}/music/battle_theme_fixed.ogg"
        "${ASSET_DIR}/music/victory_theme.ogg"
        "${ASSET_DIR}/music/defeat_theme_fixed.ogg"
        "${ASSET_DIR}/fonts/NotoSans-Bold.ttf"
        "${ASSET_DIR}/icons/zomchess.png"
        "${ASSET_DIR}/guide.txt"
        "${ASSET_DIR}/guide_vi.txt"
    VERBATIM
    COMMENT "Embedding immutable ZomChess assets"
)
add_custom_target(zomchess_assets DEPENDS "${EMBEDDED_SOURCE}" "${EMBEDDED_GUIDE}")

# Override cache paths for other installations. Defaults retain the existing
# local native and Emscripten raylib layout.
set(RAYLIB_ROOT "$ENV{HOME}/raylib" CACHE PATH "Raylib source/build root")
set(RAYLIB_NATIVE_INCLUDE "${RAYLIB_ROOT}/src" CACHE PATH "Native Raylib headers")
set(RAYLIB_NATIVE_LIB "${RAYLIB_ROOT}/src/libraylib.a" CACHE FILEPATH "Native Raylib archive")
set(RAYLIB_WEB_INCLUDE "${RAYLIB_ROOT}/src" CACHE PATH "Web Raylib headers")
set(RAYLIB_WEB_LIB "${RAYLIB_ROOT}/src/libraylib.web.a" CACHE FILEPATH "Web Raylib archive")

add_library(zomchess_core STATIC ${ZOMCHESS_CORE_SOURCES})
target_include_directories(zomchess_core PUBLIC "${PROJECT_SOURCE_DIR}/src")
target_compile_definitions(zomchess_core PUBLIC RAYLIB_BUILD)
add_executable(ZomChess ${ZOMCHESS_FRONTEND_SOURCES} "${EMBEDDED_SOURCE}" "${EMBEDDED_GUIDE}")
if(WIN32)
    target_sources(ZomChess PRIVATE src/ZomChess.rc)
endif()
target_include_directories(ZomChess PRIVATE "${GENERATED_DIR}")
target_link_libraries(ZomChess PRIVATE zomchess_core)
add_dependencies(ZomChess zomchess_assets)

if(EMSCRIPTEN)
    message(STATUS "Configuring for Emscripten / WebAssembly (Raylib)")
    target_include_directories(zomchess_core PUBLIC "${RAYLIB_WEB_INCLUDE}")
    target_compile_options(zomchess_core PRIVATE -O2)
    target_compile_options(ZomChess PRIVATE -O2)
    set_target_properties(ZomChess PROPERTIES OUTPUT_NAME "ZomChess" SUFFIX ".html")
    target_link_libraries(ZomChess PRIVATE "${RAYLIB_WEB_LIB}")
    target_link_options(ZomChess PRIVATE
        -sUSE_GLFW=3
        -sALLOW_MEMORY_GROWTH=0
        -sTOTAL_MEMORY=268435456
        -sSTACK_SIZE=1048576
        -sNO_EXIT_RUNTIME=1
        -sASYNCIFY=1
        "-sEXPORTED_FUNCTIONS=['_main','_wasm_receive_import','_malloc','_free']"
        "-sEXPORTED_RUNTIME_METHODS=['lengthBytesUTF8','stringToUTF8']"
        --preload-file "${ASSET_DIR}@/assets"
        -O2
    )
    add_custom_command(TARGET ZomChess POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_directory "${PROJECT_BINARY_DIR}" "${PROJECT_SOURCE_DIR}/web_build"
        COMMENT "Copying web build artifacts to web_build/"
    )
else()
    option(ZOMCHESS_FETCH_RAYLIB "Build pinned Raylib from source" OFF)
    if(ZOMCHESS_FETCH_RAYLIB)
        include(FetchContent)
        set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
        set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
        FetchContent_Declare(raylib
            GIT_REPOSITORY https://github.com/raysan5/raylib.git
            GIT_TAG bb96b920d34eed642a5076d21684aeb1f36ef044)
        FetchContent_MakeAvailable(raylib)
        target_link_libraries(zomchess_core PUBLIC raylib)
        set(RAYLIB_NATIVE_INCLUDE "${raylib_SOURCE_DIR}/src")
    elseif(NOT EXISTS "${RAYLIB_NATIVE_LIB}")
        message(FATAL_ERROR "Raylib not found: ${RAYLIB_NATIVE_LIB}. Set RAYLIB_ROOT or RAYLIB_NATIVE_LIB.")
    else()
        target_include_directories(zomchess_core PUBLIC "${RAYLIB_NATIVE_INCLUDE}")
        target_link_libraries(ZomChess PRIVATE "${RAYLIB_NATIVE_LIB}")
        if(WIN32)
            target_link_libraries(ZomChess PRIVATE opengl32 gdi32 winmm)
        elseif(APPLE)
            target_link_libraries(ZomChess PRIVATE "-framework Cocoa" "-framework IOKit" "-framework OpenGL" "-framework CoreVideo")
        else()
            target_link_libraries(ZomChess PRIVATE GL m pthread dl rt X11)
        endif()
    endif()
    if(MINGW)
        target_link_options(ZomChess PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    if(MSVC)
        target_compile_options(zomchess_core PRIVATE /utf-8)
        target_compile_options(ZomChess PRIVATE /utf-8)
    endif()

    option(ZOMCHESS_RELEASE_IPO "Enable interprocedural optimization for Release" ON)
    option(ZOMCHESS_RELEASE_STRIP "Strip non-runtime symbols from Release executable" ON)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
        foreach(target zomchess_core ZomChess)
            target_compile_options(${target} PRIVATE
                $<$<CONFIG:Release>:-ffunction-sections>
                $<$<CONFIG:Release>:-fdata-sections>)
        endforeach()
        target_link_options(ZomChess PRIVATE $<$<CONFIG:Release>:-Wl,--gc-sections>)
        if(ZOMCHESS_RELEASE_STRIP)
            target_link_options(ZomChess PRIVATE $<$<CONFIG:Release>:-Wl,-s>)
        endif()
        if(ZOMCHESS_RELEASE_IPO)
            include(CheckIPOSupported)
            check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error LANGUAGES CXX)
            if(ipo_supported)
                set_property(TARGET zomchess_core ZomChess PROPERTY INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
            else()
                message(STATUS "IPO unavailable: ${ipo_error}")
            endif()
        endif()
    endif()

    # The binary embeds all runtime assets. Keep only the optional hot-reload
    # guide alongside it, not duplicate music/font/screenshots.
    add_custom_command(TARGET ZomChess POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:ZomChess>/assets"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${ASSET_DIR}/guide.txt" "$<TARGET_FILE_DIR:ZomChess>/assets/guide.txt"
        VERBATIM
    )
    add_custom_target(sync-guide
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:ZomChess>/assets"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${ASSET_DIR}/guide.txt" "$<TARGET_FILE_DIR:ZomChess>/assets/guide.txt"
        VERBATIM
    )
endif()

# Headless regression target is explicitly built for verification, never part
# of the production executable and never linked to graphics/audio libraries.
if(NOT EMSCRIPTEN)
    include(CTest)
    if(BUILD_TESTING)
        add_executable(zomchess_regression EXCLUDE_FROM_ALL
            tests/gameplay_regression.cpp ${ZOMCHESS_CORE_SOURCES})
        target_include_directories(zomchess_regression PRIVATE "${PROJECT_SOURCE_DIR}/src")
        target_compile_definitions(zomchess_regression PRIVATE RAYLIB_BUILD ZOMCHESS_HEADLESS)
        add_executable(zomchess_art_regression EXCLUDE_FROM_ALL
            tests/art_regression.cpp src/art/PixelStyle.cpp)
        target_include_directories(zomchess_art_regression PRIVATE "${PROJECT_SOURCE_DIR}/src" "${RAYLIB_NATIVE_INCLUDE}")
        target_compile_definitions(zomchess_art_regression PRIVATE RAYLIB_BUILD)
        add_test(NAME art_regression COMMAND zomchess_art_regression)
        add_test(NAME visual_cues COMMAND zomchess_regression --visual-cues)
        add_test(NAME scent_navigation COMMAND zomchess_regression --scent-navigation)
        add_test(NAME tutorial_lessons COMMAND zomchess_regression --tutorial)
        add_test(NAME weather_forecast COMMAND zomchess_regression --weather-forecast)
        add_test(NAME clever_tactics COMMAND zomchess_regression --clever-tactics)
        add_test(NAME gameplay_regression
            COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tests/compare_regression.py"
                "$<TARGET_FILE:zomchess_regression>" "${PROJECT_SOURCE_DIR}/tests/gameplay_baseline.txt")
    endif()
endif()
