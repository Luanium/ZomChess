#pragma once
#include "raylib.h"
#include "GameState.h"
#include <algorithm>
#include <cstring>
#include <string>
#include <vector>
#ifndef __EMSCRIPTEN__
#include <filesystem>
namespace fs = std::filesystem;
#endif

// ── FileBrowser: directory navigation for .zom challenge files ───────────────
#ifndef __EMSCRIPTEN__
struct FileBrowser {
    enum class Mode { Open, Save };
    bool is_open = false;
    Mode mode = Mode::Open;
    char filename_buf[256] = "my_custom_challenge.zom";
    std::string current_dir;
    std::string selected_path;
    std::string error_msg;

    struct Entry { std::string name; bool is_dir; };
    std::vector<Entry> entries;

    void open(Mode m, const std::string& hint = "") {
        mode = m;
        selected_path.clear();
        error_msg.clear();
        std::string start_dir;
        std::error_code ec;
        if (!hint.empty()) {
            fs::path hp(hint);
            if (fs::is_regular_file(hp, ec)) {
                start_dir = hp.parent_path().string();
                std::string fn = hp.filename().string();
                strncpy(filename_buf, fn.c_str(), sizeof(filename_buf) - 1);
            } else {
                start_dir = fs::current_path(ec).string();
                if (m == Mode::Save && !hint.empty()) {
                    strncpy(filename_buf, hint.c_str(), sizeof(filename_buf) - 1);
                }
            }
        } else {
            start_dir = fs::current_path(ec).string();
        }
        if (start_dir.empty()) start_dir = ".";
        current_dir = start_dir;
        is_open = true;
        refresh();
    }

    void navigate(const std::string& dir) {
        current_dir = dir;
        selected_path.clear();
        error_msg.clear();
        refresh();
    }

    void refresh() {
        entries.clear();
        error_msg.clear();
        std::error_code ec;
        fs::path cur(current_dir);
        if (!fs::is_directory(cur, ec)) {
            error_msg = "Cannot open: " + current_dir;
            current_dir = fs::current_path(ec).string();
            cur = fs::path(current_dir);
            ec.clear();
        }
        fs::path parent = cur.parent_path();
        if (!parent.empty() && parent != cur) entries.push_back({"..", true});

        std::vector<Entry> dirs, files;
        fs::directory_iterator it(cur, ec);
        if (ec) { error_msg = "Read error"; return; }
        for (auto& e : it) {
            std::error_code ec2;
            std::string name = e.path().filename().string();
            if (name.empty() || name[0] == '.') continue;
            bool is_dir = e.is_directory(ec2);
            if (is_dir) {
                dirs.push_back({name, true});
            } else {
                bool is_zom = name.size() >= 4 && name.substr(name.size() - 4) == ".zom";
                if (is_zom || mode == Mode::Save) files.push_back({name, false});
            }
        }
        std::sort(dirs.begin(), dirs.end(), [](const Entry& a, const Entry& b){ return a.name < b.name; });
        std::sort(files.begin(), files.end(), [](const Entry& a, const Entry& b){ return a.name < b.name; });
        for (auto& d : dirs) entries.push_back(d);
        for (auto& f : files) entries.push_back(f);
    }
};
#endif // !__EMSCRIPTEN__

// ── Game Guide: data structures and file loader ──────────────────────────────

struct GuideEntry {
    std::string text;
    // 0 = section header (#), 1 = subsection header (##), 2 = bullet (-)
    int level = 0;
};

struct GuideSection {
    std::string title;
    bool expanded = false;
    std::vector<GuideEntry> entries; // subsection headers + bullets inside this section
};

std::vector<GuideSection> loadGuide(const std::string& path, bool vi=false);
Color zombieColor(ZombieType t);
Color terrainColor(Terrain t);
Color terrainTransitionColor(Terrain terrain, const TerrainTransitionAnimation* trans);
bool getWindAnimGridPos(const GameState& state, bool isHuman, size_t idx,
                        bool isLoot, size_t lootIdx, bool isGrenade, size_t grenadeIdx,
                        float& outX, float& outY);
Position getWarpDisplayPos(const GameState& state, Position actualPos);
bool drawCheckbox(Vector2 mouse, bool clicked, float x, float y, bool checked, const char* label, int fontSize = 15);
