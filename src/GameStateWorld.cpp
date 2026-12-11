#include "GameStateModule.h"

void GameState::check_victory_conditions() { 
    if (human.hp <= 0) game_over = true; 
    else if (current_turn > turn_limit) game_over = true;
    else { 
        bool all_dead = true; 
        for (const auto& z : zombies) { if (z->hp > 0) { all_dead = false; break; } } 
        if (all_dead) game_won = true; 
    }
    // Count newly-dead zombies using kill_counted (independent of loot_spawned)
    int kills_before = kills_this_turn;
    for (auto& z : zombies) {
        if (z->hp <= 0 && !z->kill_counted) {
            z->kill_counted = true;
            kills_this_turn++;
        }
    }
    record_multi=std::max(record_multi,kills_this_turn);
    // Queue multikill banner only when new kills just happened this call,
    // and only if no banner is already pending or actively displaying.
    if (kills_this_turn >= 2 &&
        kills_this_turn != kills_before &&
        pending_multikill_banner.empty() &&
        multikill_banner.empty()) {
        std::string banner;
        switch (kills_this_turn) {
            case 2:  banner = "DOUBLE KILL!";   break;
            case 3:  banner = "TRIPLE KILL!";   break;
            case 4:  banner = "QUADRA KILL!";   break;
            case 5:  banner = "PENTA KILL!";    break;
            case 6:  banner = "HEXA KILL!";     break;
            case 7:  banner = "ULTRA KILL!";    break;
            case 8:  banner = "MONSTER KILL!";  break;
            default: banner = "GODLIKE!!!";     break;
        }
        pending_multikill_banner = banner;
        pending_multikill_count  = kills_this_turn;
    }
    spawn_loot_for_newly_dead();
}

void GameState::propagate_gradual_forest_fire() {
    std::vector<Position> to_catch_fire;
    std::vector<Position> ice_to_melt;
    const int ortho[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
    const int all8[8][2]  = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};
    
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (grid[x][y] == Terrain::Forest) {
                // Blizzard suppresses fire-to-forest spread while active.
                // (Molotov can still convert Forest directly via set_cell_on_fire.)
                if (blizzard_active) continue;
                // Forest fire spreads orthogonally only (4 directions)
                for (const auto& d : ortho) {
                    int nx = x + d[0], ny = y + d[1];
                    if (nx >= 0 && nx < width && ny >= 0 && ny < height && grid[nx][ny] == Terrain::Fire) {
                        to_catch_fire.push_back({x, y});
                        break;
                    }
                }
            } else if (grid[x][y] == Terrain::Ice) {
                // Ice melts from fire in all 8 directions (orthogonal + diagonal)
                for (const auto& d : all8) {
                    int nx = x + d[0], ny = y + d[1];
                    if (nx >= 0 && nx < width && ny >= 0 && ny < height && grid[nx][ny] == Terrain::Fire) {
                        ice_to_melt.push_back({x, y});
                        break;
                    }
                }
            }
        }
    }

    // Melt ice adjacent to fire
    for (const auto& p : ice_to_melt) {
        grid[p.x][p.y] = Terrain::Water;
        terrain_transitions.push_back({p, Terrain::Ice, Terrain::Water, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
        thaw_loot_and_grenades_at({p});
        reactivate_mines_at({p});
        add_log(tr("[ICE] Fire heat melted ice at (" + std::to_string(p.x + 1) + ", " + std::to_string(p.y + 1) + ")!",
                   "[BANG] Nhiet lua lam tan bang tai (" + std::to_string(p.x + 1) + ", " + std::to_string(p.y + 1) + ")!"),
                ImVec4(0.5f, 0.85f, 1.0f, 1.0f));
        // Unfreeze any entity on the melted cell
        if (human.hp > 0 && human.pos == p && human.is_frozen) {
            human.is_frozen = false;
            add_log(tr("[ICE] Ice melted under Human! Unfrozen.", "[BANG] Bang tan duoi chan Nguoi! Giai bang."),
                    ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
        }
        for (auto& z : zombies) {
            if (z->hp > 0 && z->pos == p && z->is_frozen) {
                z->is_frozen = false;
                add_log(tr("[ICE] Ice melted under " + z->name + "! Unfrozen.",
                           "[BANG] Bang tan duoi chan " + z->name + "! Giai bang."),
                        ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
            }
        }
    }
    
    if (!to_catch_fire.empty()) {
        add_log(tr("[FIRE] Grass fire spreads gradually to " + std::to_string(to_catch_fire.size()) + " grass cells!",
                   "[FIRE] Lua rung lan tu tu sang " + std::to_string(to_catch_fire.size()) + " o rung tiep theo!"), ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
        for (const auto& p : to_catch_fire) {
            grid[p.x][p.y] = Terrain::Fire;
            
            // Melt adjacent ice immediately when this tile ignites
            melt_adjacent_ice(p.x, p.y);
            
            // Kích nổ mìn nếu ô này có mìn
            if (mine_grid[p.x][p.y]) {
                mine_grid[p.x][p.y] = false;
                add_log("[RADIO] Fire ignited a mine! Detonation!", ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
                queue_explosion(p.x, p.y);
            }
            
            bool exists = false;
            for (const auto& fc : fire_cells) {
                if (fc.pos == p) {
                    exists = true;
                    break;
                }
            }
            if (!exists) {
                fire_cells.push_back({p, GameConstants::Defaults::FIRE_DURATION});
            }
            
            if (human.hp > 0 && human.pos == p) {
                if (!human.is_burning) {
                    human.is_burning = true;
                    add_log(tr("[FIRE] Human is caught in the grass fire! Started burning.", "[FIRE] Human bi mac ket trong dam chay rung! Bat dau thieu dot."), ImVec4(1.0f, 0.3f, 0.0f, 1.0f));
                }
            }
            for (auto& z : zombies) {
                if (z->hp > 0 && z->pos == p) {
                    if (!z->is_burning) {
                        z->is_burning = true;
                        add_log(tr("[FIRE] " + z->name + " is caught in the grass fire! Started burning.", "[FIRE] " + z->name + " bi mac ket trong dam chay rung! Bat dau thieu dot."), ImVec4(1.0f, 0.3f, 0.0f, 1.0f));
                    }
                }
            }
        }
        // Hủy loot tại các ô rừng vừa bốc lửa
        destroy_loot_at_cells(to_catch_fire);
        check_fire_interactions();
    }
}

void GameState::set_cell_on_fire(int x, int y, int duration) {
    if (x < 0 || x >= width || y < 0 || y >= height) return;
    if (grid[x][y] == Terrain::Forest || grid[x][y] == Terrain::Dirt) {
        grid[x][y] = Terrain::Fire;
        bool exists = false;
        for (const auto& fc : fire_cells) {
            if (fc.pos.x == x && fc.pos.y == y) {
                exists = true;
                break;
            }
        }
        if (!exists) {
            fire_cells.push_back({Position{x, y}, duration});
            sfx("fire");
        }
        // Melt adjacent ice immediately when a tile ignites
        melt_adjacent_ice(x, y);
        // Kích nổ mìn nếu ô này có mìn
        if (mine_grid[x][y]) {
            mine_grid[x][y] = false;
            add_log("[RADIO] Fire ignited a mine! Detonation!", ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
            queue_explosion(x, y);
        }
        // Hủy loot tại ô vừa bốc lửa
        destroy_loot_at_cells({{x, y}});
        check_fire_interactions();
    }
}

