#include <array>
#include "GameStateModule.h"

void GameState::apply_windstorm(int dx, int dy) {
    last_environment_event = "Windstorm";
    sfx("wind");
    active_fx.type = FXType::Wind;
    active_fx.timer = GameConstants::Timing::FX_WIND_DURATION;
    active_fx.max_duration = GameConstants::Timing::FX_WIND_DURATION;
    active_fx.dx = dx;
    active_fx.dy = dy;
    active_fx.blast_cells.clear();

    struct EntityRef { bool human; size_t idx; Position pos; };
    std::vector<EntityRef> refs;
    if (human.hp > 0) refs.push_back({true, 0, human.pos});
    for (size_t i = 0; i < zombies.size(); ++i) {
        if (zombies[i]->hp > 0) refs.push_back({false, i, zombies[i]->pos});
    }

    std::sort(refs.begin(), refs.end(), [dx, dy](const EntityRef& a, const EntityRef& b) {
        return a.pos.x * dx + a.pos.y * dy > b.pos.x * dx + b.pos.y * dy;
    });

    auto initially_occupied = [&](Position p, const EntityRef& self) {
        for (const auto& other : refs) {
            if (other.human == self.human && other.idx == self.idx) continue;
            if (other.pos == p) return true;
        }
        return false;
    };
    auto currently_occupied = [&](Position p, const EntityRef& self) {
        if (!self.human && human.hp > 0 && human.pos == p) return true;
        for (size_t i = 0; i < zombies.size(); ++i) {
            if (zombies[i]->hp > 0 && (self.human || self.idx != i) && zombies[i]->pos == p) return true;
        }
        return false;
    };

    int moved = 0;
    for (const auto& ref : refs) {
        // Frozen entities cannot be pushed by wind
        if (ref.human && human.is_frozen) continue;
        if (!ref.human && zombies[ref.idx]->is_frozen) continue;

        Position current = ref.human ? human.pos : zombies[ref.idx]->pos;
        Position original = ref.pos;
        Position back{original.x - dx, original.y - dy};
        Position front{original.x + dx, original.y + dy};
        Position target{current.x + dx, current.y + dy};
        if (is_blocking_cell(front.x, front.y) || initially_occupied(front, ref)) continue;
        if (is_blocking_cell(back.x, back.y) || initially_occupied(back, ref)) continue;
        if (is_blocking_cell(target.x, target.y) || currently_occupied(target, ref)) continue;

        Position before_push = current;
        if (ref.human) human.pos = target;
        else zombies[ref.idx]->pos = target;
        wind_push_animations.push_back({ref.human, ref.idx, false, 0, false, 0, before_push, target, 0.0f, GameConstants::Timing::WIND_PUSH_DURATION});
        active_fx.blast_cells.push_back(front);
        moved++;

        // Ignite entity immediately if pushed into an existing Fire tile
        if (grid[target.x][target.y] == Terrain::Fire) {
            if (ref.human && !human.is_burning) {
                human.is_burning = true;
                add_log(tr("[FIRE] Human was blown into fire by the wind! Burning.",
                           "[LUA] Nguoi bi gio day vao lua! Bat dau chay."),
                        ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
            } else if (!ref.human && !zombies[ref.idx]->is_burning) {
                zombies[ref.idx]->is_burning = true;
                add_log(tr("[FIRE] " + zombies[ref.idx]->name + " was blown into fire by the wind! Burning.",
                           "[LUA] " + zombies[ref.idx]->name + " bi gio day vao lua! Bat dau chay."),
                        ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
            }
        }

        // Trigger mine if entity blown onto a mined tile
        if (mine_grid[target.x][target.y] && !mine_deactivated[target.x][target.y]) {
            mine_grid[target.x][target.y] = false;
            if (ref.human) {
                add_log("[RADIO] WATCH OUT! Human was blown onto a mine. Stand by for detonation!", ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
            } else {
                add_log("[RADIO] Zombie #" + std::to_string(ref.idx + 1) + " was blown onto a mine. Stand by for detonation!", ImVec4(1.0f, 0.38f, 0.22f, 1.0f));
            }
            queue_explosion(target.x, target.y);
        }
    }

    int grenades_blown = 0;
    for (size_t gi = 0; gi < active_grenades.size(); ++gi) {
        auto& g = active_grenades[gi];
        if (g.active) {
            if (g.frozen_under_ice) continue;
            Position g_target{g.pos.x + dx, g.pos.y + dy};
            if (!is_blocking_cell(g_target.x, g_target.y)) {
                Position before = g.pos;
                g.pos = g_target;
                wind_push_animations.push_back({false, 0, false, 0, true, gi, before, g_target, 0.0f, GameConstants::Timing::WIND_PUSH_DURATION});
                grenades_blown++;
            }
        }
    }

    // Gió thổi loot drops (cơ chế giống grenade)
    int loots_blown = 0;
    for (size_t li = 0; li < loot_drops.size(); ++li) {
        auto& ld = loot_drops[li];
        if (ld.frozen_under_ice) continue;
        Position l_target{ld.pos.x + dx, ld.pos.y + dy};
        if (l_target.x>=0 && l_target.x<width && l_target.y>=0 && l_target.y<height) {
            Position before = ld.pos;
            ld.pos = l_target;
            wind_push_animations.push_back({false, 0, true, li, false, 0, before, l_target, 0.0f, GameConstants::Timing::WIND_PUSH_DURATION});
            loots_blown++;
        }
    }

    std::string wind_log = "[ENV] Windstorm blows " + std::to_string(dx) + "," + std::to_string(dy) + " and pushes " + std::to_string(moved) + " entities";
    if (grenades_blown > 0) {
        wind_log += " and " + std::to_string(grenades_blown) + " grenade(s)";
    }
    if (loots_blown > 0) {
        wind_log += " and " + std::to_string(loots_blown) + " loot drop(s)";
    }
    wind_log += ".";
    add_log(wind_log, ImVec4(0.65f, 0.85f, 1.0f, 1.0f));

    // Windstorms make Forest tiles right after Fire tiles (in wind direction) become Fire tiles
    // Blizzard suppresses this wind-driven fire-to-forest spread while active.
    std::vector<Position> wind_fire_spread;
    if (!blizzard_active) {
        for (int x = 0; x < width; ++x) {
            for (int y = 0; y < height; ++y) {
                if (grid[x][y] != Terrain::Fire) continue;
                int nx = x + dx, ny = y + dy;
                if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                    if (grid[nx][ny] == Terrain::Forest) {
                        wind_fire_spread.push_back({nx, ny});
                    }
                }
            }
        }
    }
    for (const auto& p : wind_fire_spread) {
        set_cell_on_fire(p.x, p.y);
        // Ignite entities standing on the newly-burning cell
        if (human.hp > 0 && human.pos == p && !human.is_burning) {
            human.is_burning = true;
            add_log(tr("[FIRE] Wind-spread fire ignites Human!", "[LUA] Lua lan theo gio thieu dot Human!"), ImVec4(1.0f, 0.3f, 0.0f, 1.0f));
        }
        for (auto& z : zombies) {
            if (z->hp > 0 && z->pos == p && !z->is_burning) {
                z->is_burning = true;
                add_log(tr("[FIRE] Wind-spread fire ignites " + z->name + "!", "[LUA] Lua lan theo gio thieu dot " + z->name + "!"), ImVec4(1.0f, 0.3f, 0.0f, 1.0f));
            }
        }
    }
    if (!wind_fire_spread.empty()) {
        add_log(tr("[FIRE] Windstorm spreads fire to " + std::to_string(wind_fire_spread.size()) + " grass cell(s)!",
                   "[LUA] Bao gio lan lua sang " + std::to_string(wind_fire_spread.size()) + " o rung!"), ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
        destroy_loot_at_cells(wind_fire_spread);
    }

    // Sau khi gió thổi, kiểm tra loot có rơi vào ô lửa không
    check_loot_on_fire();
    check_fire_interactions();
}

void GameState::apply_heavy_rain() {
    last_environment_event = "Heavy rain";
    sfx("rain");
    active_fx.type = FXType::Rain;
    active_fx.timer = GameConstants::Timing::FX_RAIN_DURATION;
    active_fx.max_duration = GameConstants::Timing::FX_RAIN_DURATION;
    active_fx.blast_cells.clear();
    active_fx.extinguished_cells.clear();

    std::vector<Position> soaked;
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (grid[x][y] != Terrain::Dirt) continue;
            bool next_to_water = false;
            bool next_to_forest = false;
            for (const auto& d : dirs) {
                int nx = x + d[0], ny = y + d[1];
                if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                    if (grid[nx][ny] == Terrain::Water) next_to_water = true;
                    if (grid[nx][ny] == Terrain::Forest) next_to_forest = true;
                }
            }
            float threshold = next_to_water ? GameConstants::Environment::RAIN_FLOOD_THRESHOLD_WATER_ADJACENT : GameConstants::Environment::RAIN_FLOOD_THRESHOLD_ISOLATED;
            if (chance(rng) < threshold) {
                soaked.push_back({x, y});
            } else if (next_to_forest && chance(rng) < GameConstants::Environment::RAIN_FOREST_SPREAD_CHANCE) {
                // Dirt adjacent to forest may grow into forest during heavy rain
                soaked.push_back({x, y}); // will be overridden below — use separate list
            }
        }
    }

    // Separate: forest spread (dirt adjacent to forest -> forest)
    std::vector<Position> new_forest;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (grid[x][y] != Terrain::Dirt) continue;
            bool next_to_forest = false;
            for (const auto& d : dirs) {
                int nx = x + d[0], ny = y + d[1];
                if (nx >= 0 && nx < width && ny >= 0 && ny < height && grid[nx][ny] == Terrain::Forest) {
                    next_to_forest = true; break;
                }
            }
            if (next_to_forest && chance(rng) < GameConstants::Environment::RAIN_FOREST_SPREAD_CHANCE) {
                new_forest.push_back({x, y});
            }
        }
    }

    // Flood: dirt -> water (re-compute cleanly, not mixing with forest spread)
    std::vector<Position> flooded;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (grid[x][y] != Terrain::Dirt) continue;
            // Skip cells that will become forest
            bool will_forest = false;
            for (const auto& p : new_forest) { if (p.x == x && p.y == y) { will_forest = true; break; } }
            if (will_forest) continue;
            bool next_to_water = false;
            for (const auto& d : dirs) {
                int nx = x + d[0], ny = y + d[1];
                if (nx >= 0 && nx < width && ny >= 0 && ny < height && grid[nx][ny] == Terrain::Water) {
                    next_to_water = true; break;
                }
            }
            float threshold = next_to_water ? GameConstants::Environment::RAIN_FLOOD_THRESHOLD_WATER_ADJACENT : GameConstants::Environment::RAIN_FLOOD_THRESHOLD_ISOLATED;
            if (chance(rng) < threshold) flooded.push_back({x, y});
        }
    }

    for (const auto& p : flooded) {
        grid[p.x][p.y] = Terrain::Water;
        terrain_transitions.push_back({p, Terrain::Dirt, Terrain::Water, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
    }
    for (const auto& p : new_forest) {
        grid[p.x][p.y] = Terrain::Forest;
        terrain_transitions.push_back({p, Terrain::Dirt, Terrain::Forest, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
    }
    active_fx.blast_cells = flooded;

    std::vector<Position> extinguished;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (grid[x][y] == Terrain::Fire) {
                grid[x][y] = Terrain::Dirt;
                extinguished.push_back({x, y});
            }
        }
    }
    
    fire_cells.erase(std::remove_if(fire_cells.begin(), fire_cells.end(), [&](const FireCell& fc) {
        for (const auto& p : extinguished) {
            if (fc.pos == p) return true;
        }
        return false;
    }), fire_cells.end());

    active_fx.extinguished_cells = extinguished;

    std::string rain_log = "[ENV] Heavy rain floods " + std::to_string(flooded.size()) + " dirt cells";
    if (!new_forest.empty()) rain_log += ", grows " + std::to_string(new_forest.size()) + " new grass cells";
    rain_log += ", extinguishes " + std::to_string(extinguished.size()) + " fire cells.";
    add_log(rain_log, ImVec4(0.35f, 0.65f, 1.0f, 1.0f));

    int cured_count = 0;
    if (human.is_burning) {
        human.is_burning = false;
        cured_count++;
    }
    for (auto& z : zombies) {
        if (z->hp > 0 && z->is_burning) {
            z->is_burning = false;
            cured_count++;
        }
    }
    if (cured_count > 0) {
        add_log(tr("[FIRE] Heavy rain extinguished burning status for " + std::to_string(cured_count) + " entities!",
                   "[LUA] Con mua lon da dap tat trang thai burned cho " + std::to_string(cured_count) + " thuc the!"),
                ImVec4(0.35f, 0.75f, 1.0f, 1.0f));
    }
}

void GameState::apply_dark_clouds() {
    last_environment_event = "Dark clouds";
    dark_cloud_active = true;
    active_fx.type = FXType::DarkCloud;
    active_fx.timer = GameConstants::Timing::FX_DARK_CLOUD_DURATION;
    active_fx.max_duration = GameConstants::Timing::FX_DARK_CLOUD_DURATION;
    add_log("[ENV] Dark clouds cover the board until the next environment turn.", ImVec4(0.45f, 0.45f, 0.65f, 1.0f));
}

void GameState::apply_lightning_strike() {
    last_environment_event = "Lightning";
    sfx("lightning");
    std::vector<Position> cells;
    std::vector<double> weights;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (is_blocking_cell(x, y)) continue;
            Position p{x, y};
            bool entity = has_living_entity_at(p);
            double w = GameConstants::Environment::LIGHTNING_WEIGHT_DEFAULT;
            if (grid[x][y] == Terrain::Water) w *= GameConstants::Environment::LIGHTNING_WEIGHT_WATER;
            if (entity) w *= GameConstants::Environment::LIGHTNING_WEIGHT_ENTITY;
            cells.push_back(p);
            weights.push_back(w);
        }
    }
    if (cells.empty()) return;

    if (cells.empty()) return;

    // Roll number of strikes: start with 1 guaranteed, each additional strike
    // has a decaying chance to also occur, capped by available cells.
    const float EXTRA_STRIKE_CHANCE = GameConstants::Environment::LIGHTNING_EXTRA_STRIKE_CHANCE;
    std::uniform_real_distribution<float> strike_roll(0.0f, 1.0f);
    int max_possible_strikes = (int)cells.size();
    int num_strikes = 1;
    float chance = EXTRA_STRIKE_CHANCE;
    while (num_strikes < max_possible_strikes && strike_roll(rng) < chance) {
        num_strikes++;
        chance *= EXTRA_STRIKE_CHANCE;
    }

    // Pick num_strikes distinct cells using the weighted distribution
    std::vector<Position> strikes;
    std::vector<Position> pool_cells = cells;
    std::vector<double> pool_weights = weights;
    for (int s = 0; s < num_strikes && !pool_cells.empty(); ++s) {
        std::discrete_distribution<int> pick(pool_weights.begin(), pool_weights.end());
        int chosen_idx = pick(rng);
        strikes.push_back(pool_cells[chosen_idx]);
        pool_cells.erase(pool_cells.begin() + chosen_idx);
        pool_weights.erase(pool_weights.begin() + chosen_idx);
    }

    active_fx.type = FXType::Lightning;
    active_fx.timer = GameConstants::Timing::FX_LIGHTNING_DURATION;
    active_fx.max_duration = GameConstants::Timing::FX_LIGHTNING_DURATION;
    active_fx.cx = strikes[0].x;
    active_fx.cy = strikes[0].y;
    active_fx.lightning_seed = (int)rng();
    active_fx.lightning_strikes = strikes;
    active_fx.lightning_seeds.clear();
    for (size_t s = 0; s < strikes.size(); ++s) active_fx.lightning_seeds.push_back((int)rng());

    active_fx.blast_cells.clear();
    for (const auto& strike : strikes) {
        std::vector<Position> conductive_cluster = get_conductive_cluster(strike);
        for (const auto& c : conductive_cluster) active_fx.blast_cells.push_back(c);
    }

    if (strikes.size() == 1) {
        add_log("[ENV] Lightning strikes (" + std::to_string(strikes[0].x + 1) + ", " + std::to_string(strikes[0].y + 1) + ")!", ImVec4(1.0f, 1.0f, 0.35f, 1.0f));
    } else {
        add_log("[ENV] Lightning storm! " + std::to_string(strikes.size()) + " strikes hit the battlefield!", ImVec4(1.0f, 1.0f, 0.35f, 1.0f));
    }

    for (const auto& strike : strikes) {
        std::vector<Position> conductive_cluster = get_conductive_cluster(strike);

        // Hủy loot tại ô bị sét đánh trực tiếp
        destroy_loot_at_cells({strike});

        // Kích nổ mìn nếu sét đánh trúng
        if (mine_grid[strike.x][strike.y]) {
            mine_grid[strike.x][strike.y] = false;
            add_log("[ENV] Lightning struck a mine! Detonation!", ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
            queue_explosion(strike.x, strike.y);
        }

        // Melt ice at strike location
        if (grid[strike.x][strike.y] == Terrain::Ice) {
            grid[strike.x][strike.y] = Terrain::Water;
            terrain_transitions.push_back({strike, Terrain::Ice, Terrain::Water, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
            thaw_loot_and_grenades_at({strike});

            // Check if there's a deactivated mine on this ice cell
            if (mine_grid[strike.x][strike.y] && mine_deactivated[strike.x][strike.y]) {
                mine_deactivated[strike.x][strike.y] = false;
                add_log(tr("[MINE] Mine at (" + std::to_string(strike.x + 1) + ", " + std::to_string(strike.y + 1) + ") reactivated by lightning melting ice!",
                           "[MIN] Mìn o (" + std::to_string(strike.x + 1) + ", " + std::to_string(strike.y + 1) + ") hoat dong lai do set!"),
                        ImVec4(1.0f, 0.7f, 0.2f, 1.0f));
            } else {
                reactivate_mines_at({strike});
            }

            add_log(tr("[ENV] Lightning melted ice at (" + std::to_string(strike.x + 1) + ", " + std::to_string(strike.y + 1) + ")!",
                       "[MOI] Set danh tan bang o (" + std::to_string(strike.x + 1) + ", " + std::to_string(strike.y + 1) + ")!"), ImVec4(0.6f, 0.9f, 1.0f, 1.0f));

            // Unfreeze entity at the melted ice cell
            if (human.hp > 0 && human.pos == strike && human.is_frozen) {
                human.is_frozen = false;
                add_log(tr("[ICE] Lightning shattered the ice! Human unfrozen.",
                           "[BANG] Set danh vo bang! Nguoi duoc giai bang."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
            }
            for (auto& z : zombies) {
                if (z->hp > 0 && z->pos == strike && z->is_frozen) {
                    z->is_frozen = false;
                    add_log(tr("[ICE] Lightning shattered the ice! " + z->name + " unfrozen.",
                               "[BANG] Set danh vo bang! " + z->name + " duoc giai bang."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                }
            }
        }

        if (grid[strike.x][strike.y] == Terrain::Forest) {
            add_log("[ENV] Lightning set the grass at (" + std::to_string(strike.x + 1) + ", " + std::to_string(strike.y + 1) + ") on fire!", ImVec4(1.0f, 0.45f, 0.0f, 1.0f));
            set_cell_on_fire(strike.x, strike.y);
        }

        if (human.hp > 0 && human.pos == strike) {
            { const int oldHp=human.hp; human.hp = std::max(0, human.hp - GameConstants::Environment::LIGHTNING_HP_DAMAGE); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
            floating_texts.push_back({human.pos, -GameConstants::Environment::LIGHTNING_HP_DAMAGE, 1.0f, 1.0f});
            add_log("-> Human is struck by lightning! -" + std::to_string(GameConstants::Environment::LIGHTNING_HP_DAMAGE) + " HP.", ImVec4(1.0f, 0.25f, 0.25f, 1.0f));
            // Direct strike on the struck cell unfreezes the entity
            if (human.is_frozen) {
                human.is_frozen = false;
                add_log(tr("[ICE] Lightning shattered the ice! Human unfrozen.",
                           "[BANG] Set danh vo bang! Nguoi duoc giai bang."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
            }
        }
        for (auto& z : zombies) {
            if (z->hp > 0 && z->pos == strike) {
                { const int oldHp=z->hp; z->hp -= GameConstants::Environment::LIGHTNING_HP_DAMAGE; if(oldHp>0 && z->hp<oldHp) sfx(z->hp<=0?"zombie_death":"zombie_hurt"); }
                floating_texts.push_back({z->pos, -GameConstants::Environment::LIGHTNING_HP_DAMAGE, 1.0f, 1.0f});
                add_log("-> " + z->name + " is struck by lightning! -" + std::to_string(GameConstants::Environment::LIGHTNING_HP_DAMAGE) + " HP.", ImVec4(1.0f, 0.75f, 0.2f, 1.0f));
                // Direct strike on the struck cell unfreezes the entity
                if (z->is_frozen) {
                    z->is_frozen = false;
                    add_log(tr("[ICE] Lightning shattered the ice! " + z->name + " unfrozen.",
                               "[BANG] Set danh vo bang! " + z->name + " duoc giai bang."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                }
                if (z->hp <= 0 && z->type == ZombieType::Exploding) queue_explosion(z->pos.x, z->pos.y, true);
            }
        }

        // Step 1: Paralyze entities standing ON conductive (Water/Ice) cells in the cluster
        int paralyzed_count = 0;
        for (const auto& p : conductive_cluster) {
            if (human.hp > 0 && human.pos == p && !human.is_paralyzed) {
                human.is_paralyzed = true;
                paralyzed_count++;
            }
            for (auto& z : zombies) {
                if (z->hp > 0 && z->pos == p && !z->is_paralyzed) {
                    z->is_paralyzed = true;
                    paralyzed_count++;
                }
            }
        }

        // Step 2: Contact spread — entity standing orthogonally adjacent to a paralyzed
        // entity on Water/Ice also gets shocked (simulates touching a live body).
        // Only spreads one hop; entities on Dirt/Forest adjacent to empty Water/Ice are safe.
        const int adj4[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
        std::vector<Position> shocked_positions;
        for (const auto& p : conductive_cluster) {
            if (human.hp > 0 && human.pos == p && human.is_paralyzed)
                shocked_positions.push_back(human.pos);
            for (const auto& z : zombies)
                if (z->hp > 0 && z->pos == p && z->is_paralyzed)
                    shocked_positions.push_back(z->pos);
        }
        for (const auto& sp : shocked_positions) {
            for (const auto& d : adj4) {
                Position nb{sp.x + d[0], sp.y + d[1]};
                if (nb.x < 0 || nb.x >= width || nb.y < 0 || nb.y >= height) continue;
                // Entities already on conductive tiles are handled in step 1
                if (grid[nb.x][nb.y] == Terrain::Water || grid[nb.x][nb.y] == Terrain::Ice) continue;
                if (human.hp > 0 && human.pos == nb && !human.is_paralyzed) {
                    human.is_paralyzed = true;
                    paralyzed_count++;
                }
                for (auto& z : zombies) {
                    if (z->hp > 0 && z->pos == nb && !z->is_paralyzed) {
                        z->is_paralyzed = true;
                        paralyzed_count++;
                    }
                }
            }
        }

        if (!conductive_cluster.empty() || paralyzed_count > 0) {
            sfx("electricity");
            add_log("-> Electricity spreads through " + std::to_string(conductive_cluster.size()) +
                    " conductive cells; " + std::to_string(paralyzed_count) +
                    " entity/entities paralyzed.", ImVec4(0.45f, 0.9f, 1.0f, 1.0f));
        }
    }

    check_victory_conditions();
}

void GameState::apply_heatwave() {
    last_environment_event = "Heatwave";
    active_fx.type = FXType::Heatwave;  // Use Heatwave FX type
    active_fx.timer = GameConstants::Timing::FX_HEATWAVE_DURATION;
    active_fx.max_duration = GameConstants::Timing::FX_HEATWAVE_DURATION;
    active_fx.overlay_intensity = 0.0f;
    active_fx.blast_cells.clear();
    active_fx.extinguished_cells.clear();

    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    const int all_dirs[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};

    // Step 1: All ice cells melt into water
    std::vector<Position> melted_ice;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (grid[x][y] == Terrain::Ice) {
                grid[x][y] = Terrain::Water;
                melted_ice.push_back({x, y});
                terrain_transitions.push_back({Position{x, y}, Terrain::Ice, Terrain::Water, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
            }
        }
    }

    // Unfreeze any entities that were standing on now-melted ice
    if (!melted_ice.empty()) {
        thaw_loot_and_grenades_at(melted_ice);
        reactivate_mines_at(melted_ice);
        if (human.hp > 0 && human.is_frozen) {
            for (const auto& p : melted_ice) {
                if (human.pos == p) {
                    human.is_frozen = false;
                    add_log(tr("[RADIO] Human thawed out! Ice melted beneath them.",
                               "[RADIO] Nguoi duoc giai bang! Bang tan duoi chan."),
                            ImVec4(1.0f, 0.8f, 0.5f, 1.0f));
                    break;
                }
            }
        }
        for (auto& z : zombies) {
            if (z->hp > 0 && z->is_frozen) {
                for (const auto& p : melted_ice) {
                    if (z->pos == p) {
                        z->is_frozen = false;
                        add_log(tr("[RADIO] " + z->name + " thawed out! Ice melted beneath them.",
                                   "[RADIO] " + z->name + " duoc giai bang! Bang tan duoi chan."),
                                ImVec4(1.0f, 0.8f, 0.5f, 1.0f));
                        break;
                    }
                }
            }
        }
    }

    // Step 2: Water cells may evaporate. Probability decreases linearly with number of adjacent water cells.
    // 0 water neighbors -> 100% evaporate; 8 water neighbors -> 0% evaporate
    std::vector<Position> evaporated;
    // Snapshot water cells before evaporation
    std::vector<bool> is_water(static_cast<size_t>(width) * height, false);
    for (int x = 0; x < width; ++x)
        for (int y = 0; y < height; ++y)
            is_water[static_cast<size_t>(x) * height + y] = (grid[x][y] == Terrain::Water);

    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (!is_water[static_cast<size_t>(x) * height + y]) continue;
            int water_neighbors = 0;
            for (const auto& d : all_dirs) {
                int nx = x + d[0], ny = y + d[1];
                if (nx >= 0 && nx < width && ny >= 0 && ny < height && is_water[static_cast<size_t>(nx) * height + ny])
                    water_neighbors++;
            }
            // Linear: 0 neighbors -> 1.0 chance, 8 neighbors -> 0.0 chance
            float evap_chance = GameConstants::Environment::HEATWAVE_WATER_EVAPORATE_BASE * (1.0f - (water_neighbors / 8.0f));
            if (chance(rng) < evap_chance) {
                evaporated.push_back({x, y});
                terrain_transitions.push_back({Position{x, y}, Terrain::Water, Terrain::Dirt, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
            }
        }
    }
    for (const auto& p : evaporated) grid[p.x][p.y] = Terrain::Dirt;
    active_fx.extinguished_cells = evaporated; // reuse for visual

    // Step 3: Forest cells may die from drought
    std::vector<Position> dried_forest;
    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (grid[x][y] == Terrain::Forest && chance(rng) < GameConstants::Environment::HEATWAVE_FOREST_DROUGHT_CHANCE) {
                dried_forest.push_back({x, y});
                terrain_transitions.push_back({Position{x, y}, Terrain::Forest, Terrain::Dirt, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
            }
        }
    }
    for (const auto& p : dried_forest) grid[p.x][p.y] = Terrain::Dirt;

    std::string log = "[ENV] Heatwave!";
    if (!melted_ice.empty()) log += " Melted " + std::to_string(melted_ice.size()) + " ice cells.";
    if (!evaporated.empty()) log += " Evaporated " + std::to_string(evaporated.size()) + " water cells.";
    if (!dried_forest.empty()) log += " Drought killed " + std::to_string(dried_forest.size()) + " grass cells.";
    add_log(tr(log, "[MT] Nang nong gay gat! Bang tan, nuoc boc hoi, rung kho het."), ImVec4(1.0f, 0.7f, 0.2f, 1.0f));
    // Heatwave accelerates fire spread to adjacent forest
    propagate_gradual_forest_fire();
    // Nếu ô nước/băng dưới loot chuyển thành đất, human có thể nhặt ngay
    check_loot_pickup();
}

void GameState::apply_blizzard() {
    last_environment_event = "Blizzard";
    active_fx.type = FXType::Blizzard;  // Use Blizzard FX type
    active_fx.timer = GameConstants::Timing::FX_BLIZZARD_DURATION;
    active_fx.max_duration = GameConstants::Timing::FX_BLIZZARD_DURATION;
    active_fx.overlay_intensity = 0.0f;
    active_fx.blast_cells.clear();
    active_fx.extinguished_cells.clear();

    std::uniform_real_distribution<float> chance(0.0f, 1.0f);
    const int orth_dirs[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};

    // Find all water cells; randomly pick seed cells to freeze
    // When a seed freezes, its entire orthogonally-connected water cluster also freezes
    std::vector<bool> visited(static_cast<size_t>(width) * height, false);
    std::vector<Position> frozen_cells;

    for (int x = 0; x < width; ++x) {
        for (int y = 0; y < height; ++y) {
            if (grid[x][y] != Terrain::Water || visited[static_cast<size_t>(x) * height + y]) continue;
            // Roll for this cell to be a freeze seed
            if (chance(rng) >= GameConstants::Environment::BLIZZARD_FREEZE_CHANCE) continue;

            // BFS: freeze entire connected water cluster
            std::queue<Position> q;
            q.push({x, y});
            visited[static_cast<size_t>(x) * height + y] = true;
            while (!q.empty()) {
                Position cur = q.front(); q.pop();
                frozen_cells.push_back(cur);
                terrain_transitions.push_back({cur, Terrain::Water, Terrain::Ice, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
                for (const auto& d : orth_dirs) {
                    int nx = cur.x + d[0], ny = cur.y + d[1];
                    if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;
                    if (visited[static_cast<size_t>(nx) * height + ny] || grid[nx][ny] != Terrain::Water) continue;
                    visited[static_cast<size_t>(nx) * height + ny] = true;
                    q.push({nx, ny});
                }
            }
        }
    }

    for (const auto& p : frozen_cells) grid[p.x][p.y] = Terrain::Ice;
    active_fx.blast_cells = frozen_cells;

    // Đánh dấu loot và grenade đang nằm trên ô vừa đóng băng là bị kẹt dưới băng
    for (auto& ld : loot_drops) {
        for (const auto& p : frozen_cells) {
            if (ld.pos == p) { ld.frozen_under_ice = true; break; }
        }
    }
    for (auto& g : active_grenades) {
        if (g.active) {
            for (const auto& p : frozen_cells) {
                if (g.pos == p) { g.frozen_under_ice = true; break; }
            }
        }
    }

    // Apply frozen effect to entities standing on newly frozen cells
    if (human.hp > 0) {
        for (const auto& p : frozen_cells) {
            if (human.pos == p) {
                human.is_frozen = true;
                add_log(tr("[RADIO] Human frozen! Cannot act next turn.",
                           "[RADIO] Nguoi bi dong bang! Khong the hanh dong luot toi."),
                        ImVec4(0.6f, 0.8f, 1.0f, 1.0f));
                break;
            }
        }
    }

    for (auto& z : zombies) {
        if (z->hp > 0) {
            for (const auto& p : frozen_cells) {
                if (z->pos == p) {
                    z->is_frozen = true;
                    add_log(tr("[RADIO] " + z->name + " frozen solid! (Frozen until ice melts)",
                               "[RADIO] " + z->name + " bi dong cung! (Dong bang den khi bang tan)"),
                            ImVec4(0.6f, 0.8f, 1.0f, 1.0f));
                    break;
                }
            }
        }
    }

    add_log(tr("[ENV] Blizzard! " + std::to_string(frozen_cells.size()) + " water cell(s) frozen into ice.",
               "[MT] Bao tuyet! " + std::to_string(frozen_cells.size()) + " o nuoc dong bang thanh bang."),
            ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
    
    // Deactivate mines on frozen cells
    for (const auto& p : frozen_cells) {
        if (mine_grid[p.x][p.y]) {
            mine_deactivated[p.x][p.y] = true;
            add_log(tr("[MINE] Mine at (" + std::to_string(p.x + 1) + ", " + std::to_string(p.y + 1) + ") deactivated by ice!",
                       "[MIN] Mìn o (" + std::to_string(p.x + 1) + ", " + std::to_string(p.y + 1) + ") bi dong bang!"),
                    ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
        }
    }

    // Blizzard: clear burning status on all entities (fire tiles are NOT extinguished).
    // While blizzard_active, propagate_gradual_forest_fire() will skip Forest ignition.
    blizzard_active = true;

    int cured = 0;
    if (human.is_burning) { human.is_burning = false; cured++; }
    for (auto& z : zombies) {
        if (z->hp > 0 && z->is_burning) { z->is_burning = false; cured++; }
    }
    if (cured > 0) {
        add_log(tr("[FIRE] Blizzard extinguished burning status for " + std::to_string(cured) + " entity/entities!",
                   "[LUA] Bao tuyet dap tat trang thai chay cho " + std::to_string(cured) + " thuc the!"),
                ImVec4(0.5f, 0.8f, 1.0f, 1.0f));
    }
    add_log(tr("[BLIZZARD] Fire cannot spread to Grass while the blizzard lasts.",
               "[BLIZZARD] Lua khong the lan sang rung khi bao tuyet dang hoat dong."),
            ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
}

namespace {
using WeatherWeights=std::array<double,GameConstants::Environment::WEATHER_KIND_COUNT>;
WeatherWeights weatherWeights(const GameConfig& c){
    return {double(c.env_prob_clear),double(c.env_prob_wind),double(c.env_prob_rain),
        double(c.env_prob_clouds),double(c.env_prob_lightning),double(c.env_prob_heatwave),double(c.env_prob_blizzard)};
}
int drawWeather(const WeatherWeights& weights,std::mt19937& rng){
    if(std::none_of(weights.begin(),weights.end(),[](double w){return w>0;}))return 0;
    return std::discrete_distribution<int>(weights.begin(),weights.end())(rng);
}
constexpr const char* names[]={"Clear skies","Windstorm","Heavy rain","Dark clouds","Lightning","Heatwave","Blizzard"};
}
const char* GameState::forecast_name() const {
    return forecast_weather<0?"Unavailable":names[forecast_weather];
}
int GameState::forecast_confidence() const {
    auto weights=weatherWeights(active_config);
    if(std::count_if(weights.begin(),weights.end(),[](double w){return w>0;})<=1)return 100;
    return int(GameConstants::Environment::FORECAST_ACCURACY*100+.5);
}
void GameState::prepare_weather_forecast(){
    if(!active_config.enable_environment||game_over||game_won){forecast_weather=pending_weather=-1;return;}
    auto weights=weatherWeights(active_config);
    pending_weather=drawWeather(weights,rng);
    forecast_weather=pending_weather;
    weights[pending_weather]=0;
    if(std::any_of(weights.begin(),weights.end(),[](double w){return w>0;}) &&
       !std::bernoulli_distribution(GameConstants::Environment::FORECAST_ACCURACY)(rng))
        forecast_weather=drawWeather(weights,rng);
    add_log(std::string("[FORECAST] Next environment: ")+forecast_name()+".",ImVec4(.6f,.85f,.95f,1));
}
void GameState::resolve_environment_turn() {
    if (dark_cloud_active) dark_cloud_active = false;
    if (blizzard_active) blizzard_active = false;
    ambient_weather=FXType::None;
    int event=pending_weather>=0?pending_weather:drawWeather(weatherWeights(active_config),rng);
    pending_weather=forecast_weather=-1;
    if (event == 0) {
        last_environment_event = "Clear skies";
        add_log("[ENV] Clear skies. Nothing happens.", ImVec4(0.6f, 0.75f, 0.85f, 1.0f));
        active_fx = VisualFX{};
    } else if (event == 1) {
        const std::vector<std::pair<int, int>> dirs{{-1,-1},{0,-1},{1,-1},{-1,0},{1,0},{-1,1},{0,1},{1,1}};
        std::uniform_int_distribution<int> dir_dist(0, static_cast<int>(dirs.size()) - 1);
        auto [dx, dy] = dirs[dir_dist(rng)];
        apply_windstorm(dx, dy);
    } else if (event == 2) {
        apply_heavy_rain();
    } else if (event == 3) {
        apply_dark_clouds();
    } else if (event == 4) {
        apply_lightning_strike();
    } else if (event == 5) {
        apply_heatwave();
    } else {
        apply_blizzard();
    }
    switch(active_fx.type){
        case FXType::Rain:case FXType::Wind:case FXType::Heatwave:case FXType::Blizzard:
            ambient_weather=active_fx.type;
            ambient_wind_dx=active_fx.dx;ambient_wind_dy=active_fx.dy;break;
        default:break;
    }
}

void GameState::start_environment_phase() {
    if (game_over || game_won || !active_config.enable_environment) return;
    phase = TurnPhase::EnvironmentAnimating;
    environment_action_timer = 0.0f;
    resolve_environment_turn();
}

void GameState::finish_environment_phase() {
    if (!game_over) {
        current_turn++;
        kills_this_turn = 0; // Reset at start of each new human turn
        pending_multikill_banner.clear();
        for (auto& z : zombies) if (z->hp > 0) z->kill_counted = false;

        // Detonate grenades thrown by Human — they explode at the start of Human's turn
        bool grenade_exploded = false;
        active_grenades.erase(std::remove_if(active_grenades.begin(), active_grenades.end(),
            [&](GrenadeTimer& g) {
                if (!g.active || !g.thrown_by_human || g.frozen_under_ice) return false;
                if (--g.turns_left > 0) return false;
                kills_this_turn = 0; // each grenade detonation is its own substep
                pending_multikill_banner.clear();
                for (auto& z : zombies) if (z->hp > 0) z->kill_counted = false;
                add_log("[RADIO] Grenade detonates at the start of Human's turn!", ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
                queue_explosion(g.pos.x, g.pos.y);
                grenade_exploded = true;
                return true;
            }), active_grenades.end());

        std::uniform_int_distribution<int> dist_stam(GameConstants::Defaults::STAMINA_REGEN_MIN, GameConstants::Defaults::STAMINA_REGEN_MAX);
        if (active_config.fixed_stamina) {
            human.stamina = human.is_paralyzed ? 0 : active_config.initial_stamina;
        } else {
            human.stamina = human.is_paralyzed ? 0 : std::min(GameConstants::Defaults::STAMINA_REGEN_MAX, human.stamina + dist_stam(rng));
        }
        if (human.is_paralyzed) {
            add_log("[SHOCK] Human is paralyzed this turn and cannot act.", ImVec4(0.45f, 0.9f, 1.0f, 1.0f));
        }
        if (human_sick_stamina_penalty) {
            if (human.stamina > 0) {
                human.stamina = std::max(0, human.stamina - GameConstants::Logic::HUMAN_SICK_ZOMBIA_STAMINA_PENALTY);
                add_log(tr("[INFECT] Sick Zombie bite penalty! Stamina reduced by 1.", "[LAY NHIEM] Hieu ung Zombie nhiem doc! Tru 1 stamina."), ImVec4(0.82f, 0.93f, 0.24f, 1.0f));
            }
            human_sick_stamina_penalty = false;
        }
        check_fire_interactions();
    }

    phase = TurnPhase::HumanTurn;
    input_mode = InputMode::MoveMode;
    add_log("=== HUMAN TURN " + std::to_string(current_turn) + " START ===", ImVec4(1.0f, 0.95f, 0.25f, 1.0f));
    turn_banner_fx.type = FXType::Electricity;
    turn_banner_fx.timer = GameConstants::Timing::FX_TURN_BANNER_DURATION;
    turn_banner_fx.max_duration = GameConstants::Timing::FX_TURN_BANNER_DURATION;
    turn_banner_fx.banner_text = "";
    // Fire spreads once after environment phase ends
    //propagate_gradual_forest_fire();
    check_victory_conditions();
    if(!game_over && !game_won && sfx_enabled) sfx("turn_start");
    prepare_weather_forecast();
}

void GameState::update_environment_logic(float dt) {
    if (phase != TurnPhase::EnvironmentAnimating) return;
    
    // Update terrain transitions
    for (auto it = terrain_transitions.begin(); it != terrain_transitions.end();) {
        it->timer += dt;
        if (it->timer >= it->max_duration) {
            it = terrain_transitions.erase(it);
        } else {
            ++it;
        }
    }
    
    // Simply wait for the active environment FX animation to finish!
    if (active_fx.type != FXType::None) {
        return;
    }
    
    // Grenade countdown in environment phase is removed — grenades now detonate
    // at the start of the owner's next turn (human or clever zombie).
    // Only clean up grenades that somehow have turns_left <= 0 (safety fallback).
    bool triggered_explosion = false;
    active_grenades.erase(std::remove_if(active_grenades.begin(), active_grenades.end(),
        [&](GrenadeTimer& g) {
            if (!g.active) return true;
            if (!g.frozen_under_ice && g.turns_left <= 0) {
                add_log("[RADIO] Grenade timer expires. Detonation!", ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
                queue_explosion(g.pos.x, g.pos.y);
                triggered_explosion = true;
                return true;
            }
            return false;
        }), active_grenades.end());
    
    if (triggered_explosion) {
        return;
    }
    
    if(resolve_airstrike(2)) return;
    finish_environment_phase();
}

