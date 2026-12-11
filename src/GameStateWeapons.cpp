#include "GameStateModule.h"

void GameState::handle_weapon_click(int tx, int ty, float cellSize, float boardOffset) { 
    if (human.stamina < action_cost(input_mode)) { 
        input_mode = InputMode::MoveMode; 
        return; 
    }
    // Reset per substep — accumulate kills from this action + all chains
    kills_this_turn = 0;
    pending_multikill_banner.clear();
    for (auto& z : zombies) if (z->hp > 0) z->kill_counted = false;
    Position target{tx, ty}; 
    sf::Vector2f hCenter = getCellCenter(human.pos.x, human.pos.y, cellSize, boardOffset); 
    sf::Vector2f tCenter = getCellCenter(tx, ty, cellSize, boardOffset); 

    if (input_mode == InputMode::TargetPistol || input_mode == InputMode::TargetShotgun || 
        input_mode == InputMode::TargetGrenade || input_mode == InputMode::TargetMolotov) {
        if (std::abs(tx - human.pos.x) > 1 || std::abs(ty - human.pos.y) > 1 || (tx == human.pos.x && ty == human.pos.y)) {
            return; // Ignore clicks outside the directional arrows
        }
    }

    if (input_mode == InputMode::TargetKnife) { 
        if (distance(human.pos, target) <= GameConstants::Weapons::KNIFE_RANGE) { 
            for (size_t i = 0; i < zombies.size(); ++i) { 
                if (zombies[i]->hp > 0 && zombies[i]->pos == target) { 
                    { const int oldHp=zombies[i]->hp; zombies[i]->hp -= GameConstants::Weapons::KNIFE_DAMAGE; if(oldHp>0 && zombies[i]->hp<oldHp) sfx(zombies[i]->hp<=0?"zombie_death":"zombie_hurt"); }
                    floating_texts.push_back({zombies[i]->pos, -GameConstants::Weapons::KNIFE_DAMAGE, 1.0f, 1.0f});
                    human.stamina -= GameConstants::Weapons::KNIFE_STAMINA_COST; 
                    add_log("[RADIO] Blade connects with Zombie #" + std::to_string(i + 1) + ".", ImVec4(0.35f, 1.0f, 0.7f, 1.0f));
                    sfx("knife");
                    active_fx.type = FXType::Knife; 
                    active_fx.visual_actor = VisualFX::HumanActor;
                    active_fx.visual_target = static_cast<int>(i);
                    active_fx.visual_damage = GameConstants::Weapons::KNIFE_DAMAGE;
                    active_fx.visual_origin = human.pos;
                    active_fx.visual_direction = Position{tx-human.pos.x,ty-human.pos.y};
                    active_fx.visual_grenade = static_cast<size_t>(-1);
                    active_fx.timer = GameConstants::Timing::FX_KNIFE_DURATION; 
                    active_fx.max_duration = GameConstants::Timing::FX_KNIFE_DURATION; 
                    active_fx.start_p = hCenter; 
                    active_fx.end_p = tCenter; 
                    if (zombies[i]->hp <= 0 && zombies[i]->type == ZombieType::Exploding) queue_explosion(target.x, target.y, true); 
                    input_mode = InputMode::MoveMode; 
                    check_victory_conditions(); 
                    return; 
                } 
            } 
        } 
    } else if (input_mode == InputMode::TargetPistol) { 
        if (human.pistol_ammo <= 0) { input_mode = InputMode::MoveMode; return; } 
        auto [vx, vy] = get_8_direction(tx - human.pos.x, ty - human.pos.y); 
        if (vx == 0 && vy == 0) return; 
        human.pistol_ammo -= 1; 
        human.stamina -= GameConstants::Weapons::PISTOL_STAMINA_COST; 
        sfx("pistol");
        Position hit_pos = human.pos; 
        bool hit_something = false; 

        for (int step = 1; step <= GameConstants::Weapons::PISTOL_RANGE; ++step) { 
            int cx = human.pos.x + vx * step; 
            int cy = human.pos.y + vy * step; 
            if (cx < 0 || cx >= width || cy < 0 || cy >= height) { 
                break; 
            } 
            if (grid[cx][cy] == Terrain::Wall) {
                hit_pos = {cx, cy};
                break;
            }
            // Mine blocks bullet only if it's not deactivated (frozen under ice)
            if (mine_grid[cx][cy] && !mine_deactivated[cx][cy]) {
                hit_pos = {cx, cy};
                hit_something = true;
                break;
            }
            hit_pos = {cx, cy}; 
            for (size_t i = 0; i < zombies.size(); ++i) { 
                if (zombies[i]->hp > 0 && zombies[i]->pos == Position{cx, cy}) { 
                    hit_something = true; break; 
                } 
            } 
            if (hit_something) break; 
        } 

        active_fx.type = FXType::Pistol; 
        active_fx.visual_actor = VisualFX::HumanActor;
        active_fx.visual_target = VisualFX::NoActor;
        active_fx.visual_damage = 0;
        active_fx.visual_origin = human.pos;
        active_fx.visual_direction = Position{vx,vy};
        active_fx.visual_grenade = static_cast<size_t>(-1);
        active_fx.timer = GameConstants::Timing::FX_PISTOL_DURATION; 
        active_fx.max_duration = GameConstants::Timing::FX_PISTOL_DURATION; 
        active_fx.start_p = hCenter; 
        active_fx.end_p = getCellCenter(hit_pos.x, hit_pos.y, cellSize, boardOffset); 

        bool any_target = false;
        if (mine_grid[hit_pos.x][hit_pos.y] && !mine_deactivated[hit_pos.x][hit_pos.y]) {
            any_target = true;
            mine_grid[hit_pos.x][hit_pos.y] = false;
            add_log("[RADIO] Pistol shot hit a mine! Detonation!", ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
            queue_explosion(hit_pos.x, hit_pos.y);
        } else {
            for (size_t i = 0; i < zombies.size(); ++i) { 
                if (zombies[i]->hp > 0 && zombies[i]->pos == hit_pos) { 
                    any_target = true;
                    int dist = distance(human.pos, hit_pos); 
                    double chance = std::exp(-((double)(dist - 1) / GameConstants::Weapons::PISTOL_ACCURACY_LAMBDA));
                    std::uniform_real_distribution<double> dist_chance(0.0, 1.0); 
                    if (dist_chance(rng) <= chance) { 
                        { const int oldHp=zombies[i]->hp; zombies[i]->hp -= GameConstants::Weapons::PISTOL_DAMAGE; if(oldHp>0 && zombies[i]->hp<oldHp) sfx(zombies[i]->hp<=0?"zombie_death":"zombie_hurt"); }
                        floating_texts.push_back({zombies[i]->pos, -GameConstants::Weapons::PISTOL_DAMAGE, 1.0f, 1.0f});
                        add_log("[RADIO] Pistol round lands on Zombie #" + std::to_string(i + 1) + ".", ImVec4(1.0f, 0.95f, 0.35f, 1.0f));
                        if (zombies[i]->hp <= 0 && zombies[i]->type == ZombieType::Exploding) queue_explosion(hit_pos.x, hit_pos.y, true); 
                    } else {
                        add_log("[RADIO] Pistol round misses Zombie #" + std::to_string(i + 1) + ".", ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
                    }
                    break; 
                } 
            }
        }
        if (!any_target) add_log("[RADIO] Pistol shot hits no target.", ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
    } else if (input_mode == InputMode::TargetShotgun) { 
        if (human.shotgun_ammo <= 0) { input_mode = InputMode::MoveMode; return; } 
        auto [vx, vy] = get_8_direction(tx - human.pos.x, ty - human.pos.y); 
        if (vx == 0 && vy == 0) return; 
        human.shotgun_ammo -= 1; 
        human.stamina -= GameConstants::Weapons::SHOTGUN_STAMINA_COST; 
        sfx("shotgun");
        active_fx.type = FXType::Shotgun; 
        active_fx.visual_actor = VisualFX::HumanActor;
        active_fx.visual_target = VisualFX::NoActor;
        active_fx.visual_damage = 0;
        active_fx.visual_origin = human.pos;
        active_fx.visual_direction = Position{vx,vy};
        active_fx.visual_grenade = static_cast<size_t>(-1);
        active_fx.timer = GameConstants::Timing::FX_SHOTGUN_DURATION; 
        active_fx.max_duration = GameConstants::Timing::FX_SHOTGUN_DURATION; 
        active_fx.blast_cells.clear(); 
        active_fx.start_p = hCenter; 

        // CHECK IF THE FIRST CELL (PEAK OF CONE) IS A WALL!
        int first_x = human.pos.x + vx;
        int first_y = human.pos.y + vy;
        bool is_first_cell_wall = false;
        if (first_x >= 0 && first_x < width && first_y >= 0 && first_y < height) {
            if (grid[first_x][first_y] == Terrain::Wall) {
                is_first_cell_wall = true;
            }
        }

        if (is_first_cell_wall) {
            // Recoil target (1 step opposite to fire direction)
            int rx = human.pos.x - vx;
            int ry = human.pos.y - vy;
            
            bool can_recoil = false;
            if (rx >= 0 && rx < width && ry >= 0 && ry < height) {
                if (grid[rx][ry] != Terrain::Wall) {
                    bool zombie_behind = false;
                    for (const auto& z : zombies) {
                        if (z->hp > 0 && z->pos == Position{rx, ry}) {
                            zombie_behind = true;
                            break;
                        }
                    }
                    if (!zombie_behind) {
                        can_recoil = true;
                    }
                }
            }
            
            grid[first_x][first_y] = Terrain::Dirt;
            if (can_recoil) {
                human.pos = {rx, ry};
                add_log("[RADIO] Shotgun recoil pushes Human back 1 tile.", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                check_fire_interactions();
                check_mine_interactions();
            } else {
                { const int oldHp=human.hp; human.hp = std::max(0, human.hp - GameConstants::Weapons::SHOTGUN_WALL_IMPACT_DAMAGE); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
                floating_texts.push_back({human.pos, -GameConstants::Weapons::SHOTGUN_WALL_IMPACT_DAMAGE, 1.0f, 1.0f});
                add_log("[RADIO] Recoil impact! Human loses 1 HP and the wall is destroyed.", ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
            }
            
            // Recoil completely blocks the blast: exit early
            input_mode = InputMode::MoveMode;
            check_victory_conditions();
            return;
        }

        if (vx != 0 && vy != 0) {
            int first_x = human.pos.x + vx;
            int first_y = human.pos.y + vy;
            // Diagonal shot: Half of 4x4 square with vertex at (1,1) relative to player, reaching (1,4) and (4,1)
            for (int dx_step = 0; dx_step <= GameConstants::Weapons::SHOTGUN_RANGE; ++dx_step) {
                for (int dy_step = 0; dy_step <= GameConstants::Weapons::SHOTGUN_RANGE; ++dy_step) {
                    if (dx_step + dy_step <= GameConstants::Weapons::SHOTGUN_RANGE) {
                        int fx = human.pos.x + vx + dx_step * vx;
                        int fy = human.pos.y + vy + dy_step * vy;
                        if (fx >= 0 && fx < width && fy >= 0 && fy < height) {
                            bool is_front_wall = (fx == first_x && fy == first_y && grid[fx][fy] == Terrain::Wall);
                            if (!is_front_wall && grid[fx][fy] == Terrain::Wall) continue;
                            if (!is_blocked_by_wall(Position{first_x, first_y}, Position{fx, fy})) {
                                active_fx.blast_cells.push_back({fx, fy});
                            }
                        }
                    }
                }
            }
        } else {
            // Straight shot: 3-step expanding cone (exactly 9 cells)
            int first_x = human.pos.x + vx;
            int first_y = human.pos.y + vy;
            int px = -vy, py = vx; 
            for (int step = 1; step <= GameConstants::Weapons::SHOTGUN_RANGE; ++step) { 
                int cx = human.pos.x + vx * step; 
                int cy = human.pos.y + vy * step; 
                int spread = step - 1; 
                for (int s = -spread; s <= spread; ++s) { 
                    int fx = cx + px * s; 
                    int fy = cy + py * s; 
                    if (fx >= 0 && fx < width && fy >= 0 && fy < height) {
                        bool is_front_wall = (fx == first_x && fy == first_y && grid[fx][fy] == Terrain::Wall);
                        if (!is_front_wall && grid[fx][fy] == Terrain::Wall) continue;
                        if (!is_blocked_by_wall(Position{first_x, first_y}, Position{fx, fy})) {
                            active_fx.blast_cells.push_back({fx, fy});
                        }
                    }
                } 
            }
        } 

        // Hủy loot trong vùng đạn shotgun
        destroy_loot_at_cells(active_fx.blast_cells);

        // Destroy any Wall tile included in blast_cells (only the direct-front wall qualifies)
        for (const auto& cell : active_fx.blast_cells) {
            if (grid[cell.x][cell.y] == Terrain::Wall) {
                grid[cell.x][cell.y] = Terrain::Dirt;
                add_log("[RADIO] Shotgun blast destroyed wall at (" + std::to_string(cell.x + 1) + ", " + std::to_string(cell.y + 1) + ")!", ImVec4(1.0f, 0.7f, 0.3f, 1.0f));
            }
        }

        // Kích nổ mìn nếu bị bắn trúng
        for (const auto& cell : active_fx.blast_cells) {
            if (mine_grid[cell.x][cell.y] && !mine_deactivated[cell.x][cell.y]) {
                mine_grid[cell.x][cell.y] = false;
                add_log("[RADIO] Shotgun blast hit a mine! Detonation!", ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
                queue_explosion(cell.x, cell.y);
            }
        }

        struct HitZombie {
            size_t index;
            int dist_proj;
        };
        std::vector<HitZombie> hit_zombies;
        for (size_t i = 0; i < zombies.size(); ++i) {
            if (zombies[i]->hp <= 0) continue;
            Position z_pos = zombies[i]->pos;
            if (grid[z_pos.x][z_pos.y] == Terrain::Wall) continue;
            
            bool is_in_blast = false;
            for (auto p : active_fx.blast_cells) {
                if (p == z_pos) {
                    is_in_blast = true;
                    break;
                }
            }
            if (is_in_blast) {
                int proj = z_pos.x * vx + z_pos.y * vy;
                hit_zombies.push_back({i, proj});
            }
        }

        std::sort(hit_zombies.begin(), hit_zombies.end(), [](const HitZombie& a, const HitZombie& b) {
            return a.dist_proj > b.dist_proj;
        });

        for (auto hz : hit_zombies) {
            size_t i = hz.index;
            if (zombies[i]->hp <= 0) continue;

            { const int oldHp=zombies[i]->hp; zombies[i]->hp -= GameConstants::Weapons::SHOTGUN_DAMAGE; if(oldHp>0 && zombies[i]->hp<oldHp) sfx(zombies[i]->hp<=0?"zombie_death":"zombie_hurt"); }
            floating_texts.push_back({zombies[i]->pos, -GameConstants::Weapons::SHOTGUN_DAMAGE, 1.0f, 1.0f});
            add_log("[RADIO] Shotgun blast rips through Zombie #" + std::to_string(i + 1) + ".", ImVec4(1.0f, 0.8f, 0.35f, 1.0f));

            // Shotgun blast unfreezes frozen zombies
            if (zombies[i]->is_frozen) {
                zombies[i]->is_frozen = false;
                add_log(tr("[ICE] Shotgun blast shattered the ice! Zombie #" + std::to_string(i + 1) + " unfrozen.",
                           "[BANG] Dan shotgun vo bang! Zombie #" + std::to_string(i + 1) + " duoc giai bang."),
                        ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
            }

            if (zombies[i]->hp <= 0) {
                if (zombies[i]->type == ZombieType::Exploding) {
                    queue_explosion(zombies[i]->pos.x, zombies[i]->pos.y, true);
                }
                continue;
            }

            int rx = zombies[i]->pos.x + vx;
            int ry = zombies[i]->pos.y + vy;

            if (rx < 0 || rx >= width || ry < 0 || ry >= height || grid[rx][ry] == Terrain::Wall) {
                { const int oldHp=zombies[i]->hp; zombies[i]->hp -= GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE; if(oldHp>0 && zombies[i]->hp<oldHp) sfx(zombies[i]->hp<=0?"zombie_death":"zombie_hurt"); }
                floating_texts.push_back({zombies[i]->pos, -GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE, 1.0f, 1.0f});
                if (zombies[i]->hp <= 0 && zombies[i]->type == ZombieType::Exploding) {
                    queue_explosion(zombies[i]->pos.x, zombies[i]->pos.y, true);
                }
            } else {
                size_t blocking_zombie_idx = -1;
                bool is_blocked_by_zombie = false;
                for (size_t k = 0; k < zombies.size(); ++k) {
                    if (zombies[k]->hp > 0 && zombies[k]->pos == Position{rx, ry}) {
                        is_blocked_by_zombie = true;
                        blocking_zombie_idx = k;
                        break;
                    }
                }

                if (is_blocked_by_zombie) {
                    { const int oldHp=zombies[i]->hp; zombies[i]->hp -= GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE; if(oldHp>0 && zombies[i]->hp<oldHp) sfx(zombies[i]->hp<=0?"zombie_death":"zombie_hurt"); }
                    floating_texts.push_back({zombies[i]->pos, -GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE, 1.0f, 1.0f});

                    { const int oldHp=zombies[blocking_zombie_idx]->hp; zombies[blocking_zombie_idx]->hp -= GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE; if(oldHp>0 && zombies[blocking_zombie_idx]->hp<oldHp) sfx(zombies[blocking_zombie_idx]->hp<=0?"zombie_death":"zombie_hurt"); }
                    floating_texts.push_back({zombies[blocking_zombie_idx]->pos, -GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE, 1.0f, 1.0f});

                    add_log("[RADIO] Zombie #" + std::to_string(i + 1) + " collided with Zombie #" + std::to_string(blocking_zombie_idx + 1) + ". Both take 1 collision damage.", ImVec4(1.0f, 0.4f, 0.4f, 1.0f));

                    if (zombies[i]->hp <= 0 && zombies[i]->type == ZombieType::Exploding) {
                        queue_explosion(zombies[i]->pos.x, zombies[i]->pos.y, true);
                    }
                    if (zombies[blocking_zombie_idx]->hp <= 0 && zombies[blocking_zombie_idx]->type == ZombieType::Exploding) {
                        queue_explosion(zombies[blocking_zombie_idx]->pos.x, zombies[blocking_zombie_idx]->pos.y, true);
                    }
                } else {
                    zombies[i]->pos = {rx, ry};
                    // Unfreeze entity when pushed by shotgun
                    if (zombies[i]->is_frozen) {
                        zombies[i]->is_frozen = false;
                        add_log(tr("[ICE] Shotgun knockback unfroze Zombie #" + std::to_string(i + 1) + "!",
                                   "[BANG] Luc giat shotgun giai bang Zombie #" + std::to_string(i + 1) + "!"), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                    }
                    // Ignite zombie if pushed into Fire
                    if (grid[rx][ry] == Terrain::Fire && !zombies[i]->is_burning) {
                        zombies[i]->is_burning = true;
                        add_log(tr("[FIRE] Zombie #" + std::to_string(i + 1) + " was knocked into fire! Burning.",
                                   "[LUA] Zombie #" + std::to_string(i + 1) + " bi day vao lua! Bat dau chay."),
                                ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
                    }
                }
            }
        }
        check_fire_interactions();
    } else if (input_mode == InputMode::TargetGrenade) { 
        if (human.grenades <= 0) { input_mode = InputMode::MoveMode; return; } 
        auto [vx, vy] = get_8_direction(tx - human.pos.x, ty - human.pos.y); 
        if (vx == 0 && vy == 0) return; 
        human.grenades -= 1; 
        human.stamina -= GameConstants::Weapons::GRENADE_STAMINA_COST; 
        sfx("grenade_land");
        std::uniform_int_distribution<int> dist_steps(GameConstants::Weapons::GRENADE_MIN_STEPS, GameConstants::Weapons::GRENADE_MAX_STEPS); 
        int total_steps = dist_steps(rng); 
        
        Position landing_pos = human.pos;
        bool all_walls = true;
        for (int step = 1; step <= total_steps; ++step) { 
            int nx = human.pos.x + vx * step; 
            int ny = human.pos.y + vy * step; 
            if (nx < 0 || nx >= width || ny < 0 || ny >= height) break; 
            if (grid[nx][ny] != Terrain::Wall) {
                landing_pos = {nx, ny};
                all_walls = false;
            }
        } 
        int cx = landing_pos.x;
        int cy = landing_pos.y;
        
        if (all_walls) {
            add_log("[RADIO] Stupid! That direction is full of walls, the grenade falls at Human's feet and explodes immediately!", ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
            queue_explosion(human.pos.x, human.pos.y);
        } else {
            GrenadeTimer g;
            g.active = true; 
            g.pos = {cx, cy}; 
            g.turns_left = GameConstants::Weapons::GRENADE_FUSE_TURNS; // Explodes after 1 ZombieAnimating phases
            g.thrown_by_human = true;
            active_grenades.push_back(g);
            
            // Trigger grenade throw flying animation
            sf::Vector2f hCenter = getCellCenter(human.pos.x, human.pos.y, cellSize, boardOffset);
            sf::Vector2f tCenter = getCellCenter(cx, cy, cellSize, boardOffset);
            active_fx.type = FXType::GrenadeFly;
            active_fx.visual_actor = VisualFX::HumanActor;
            active_fx.visual_target = VisualFX::NoActor;
            active_fx.visual_damage = 0;
            active_fx.visual_origin = human.pos;
            active_fx.visual_direction = Position{vx,vy};
            active_fx.visual_grenade = active_grenades.size()-1;
            active_fx.timer = GameConstants::Timing::FX_GRENADE_FLY_DURATION;
            active_fx.max_duration = GameConstants::Timing::FX_GRENADE_FLY_DURATION;
            active_fx.start_p = hCenter;
            active_fx.end_p = tCenter;

            add_log("[RADIO] Grenade launched to (" + std::to_string(cx + 1) + ", " + std::to_string(cy + 1) + "), fuse is live.", ImVec4(0.6f, 1.0f, 0.55f, 1.0f));
        }
    } else if (input_mode == InputMode::TargetMolotov) {
        if (human.molotovs <= 0) { input_mode = InputMode::MoveMode; return; }
        auto [vx, vy] = get_8_direction(tx - human.pos.x, ty - human.pos.y); 
        if (vx == 0 && vy == 0) return; 
        
        human.molotovs -= 1; human.stamina -= GameConstants::Weapons::MOLOTOV_STAMINA_COST;
        sfx("molotov");
        std::uniform_int_distribution<int> dist_steps(GameConstants::Weapons::MOLOTOV_MIN_STEPS, GameConstants::Weapons::MOLOTOV_MAX_STEPS); 
        int max_steps = dist_steps(rng); 
        
        Position landing_pos = human.pos;
        bool hit_zombie = false;
        bool all_walls = true;
        
        for (int step = 1; step <= max_steps; ++step) { 
            int cx = human.pos.x + vx * step; 
            int cy = human.pos.y + vy * step; 
            if (cx < 0 || cx >= width || cy < 0 || cy >= height) break; 
            
            if (grid[cx][cy] != Terrain::Wall) {
                landing_pos = {cx, cy};
                all_walls = false;
            }
            
            bool current_zombie_hit = false;
            for (size_t i = 0; i < zombies.size(); ++i) { 
                if (zombies[i]->hp > 0 && zombies[i]->pos == Position{cx, cy}) { 
                    landing_pos = {cx, cy};
                    all_walls = false;
                    // Frozen entity hit by molotov: unfreeze instead of ignite, no fire spread
                    if (zombies[i]->is_frozen) {
                        zombies[i]->is_frozen = false;
                        add_log(tr("-> Molotov hit frozen " + zombies[i]->name + "! Ice melted — unfrozen but not ignited. No fire spread.",
                                   "-> Bom xang trung " + zombies[i]->name + " dang dong bang! Bang tan — giai bang nhung khong chay. Khong lan lua."),
                                ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
                        hit_zombie = true;
                        current_zombie_hit = true;
                    } else {
                        { const int oldHp=zombies[i]->hp; zombies[i]->hp -= GameConstants::Weapons::MOLOTOV_IMPACT_DAMAGE; if(oldHp>0 && zombies[i]->hp<oldHp) sfx(zombies[i]->hp<=0?"zombie_death":"zombie_hurt"); }
                        floating_texts.push_back({zombies[i]->pos, -GameConstants::Weapons::MOLOTOV_IMPACT_DAMAGE, 1.0f, 1.0f});
                        if (zombies[i]->hp <= 0 && zombies[i]->type == ZombieType::Exploding) {
                            queue_explosion(zombies[i]->pos.x, zombies[i]->pos.y, true);
                        }
                        
                        if (grid[cx][cy] == Terrain::Water) {
                            add_log(tr("-> Molotov hit " + zombies[i]->name + " in water! Target took 1 impact damage, but fire fizzled.",
                                       "-> Bom xang trung " + zombies[i]->name + " duoi nuoc! Mat 1 mau va lua bi dap tat."), ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                            zombies[i]->is_burning = false;
                        } else {
                            add_log(tr("-> Molotov hit " + zombies[i]->name + " directly! Took 1 impact damage and ignited.",
                                       "-> Bom xang trung " + zombies[i]->name + " truc tiep! Mat 1 mau va bi boc chay."), ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                            zombies[i]->is_burning = false; // Temporarily false so check_fire_interactions ignites it without extra immediate damage
                        }
                        hit_zombie = true;
                        current_zombie_hit = true;
                    }
                    break; 
                } 
            } 
            if (current_zombie_hit) break;
        }
        Position hit_pos = landing_pos;
        
        if (all_walls) {
            add_log("[RADIO] Stupid! That direction is full of walls, the molotov falls at Human's feet and ignites immediately!", ImVec4(1.0f, 0.3f, 0.0f, 1.0f));
        } else {
            sf::Vector2f hCenter = getCellCenter(human.pos.x, human.pos.y, cellSize, boardOffset);
            active_fx.type = FXType::Molotov; 
            active_fx.visual_actor = VisualFX::HumanActor;
            active_fx.visual_target = VisualFX::NoActor;
            active_fx.visual_damage = 0;
            active_fx.visual_origin = human.pos;
            active_fx.visual_direction = Position{vx,vy};
            active_fx.visual_grenade = static_cast<size_t>(-1);
            active_fx.timer = GameConstants::Timing::FX_MOLOTOV_DURATION; 
            active_fx.max_duration = GameConstants::Timing::FX_MOLOTOV_DURATION; 
            active_fx.start_p = hCenter; 
            active_fx.end_p = getCellCenter(hit_pos.x, hit_pos.y, cellSize, boardOffset);
        }
        
        if (grid[hit_pos.x][hit_pos.y] == Terrain::Water) {
            // Molotov fizzles in water — no heat transfer, no ice melting
            add_log("-> Molotov landed in water. Fizzled out!", ImVec4(0.4f, 0.6f, 1.0f, 1.0f));
        } else if (grid[hit_pos.x][hit_pos.y] == Terrain::Ice) {
            grid[hit_pos.x][hit_pos.y] = Terrain::Water;
            terrain_transitions.push_back({hit_pos, Terrain::Ice, Terrain::Water, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
            thaw_loot_and_grenades_at({hit_pos});
            reactivate_mines_at({hit_pos});
            add_log(tr("[ICE] Molotov melted the ice at (" + std::to_string(hit_pos.x + 1) + ", " + std::to_string(hit_pos.y + 1) + ")! Ice -> Water.",
                       "[BANG] Bom xang lam tan chay bang tai (" + std::to_string(hit_pos.x + 1) + ", " + std::to_string(hit_pos.y + 1) + ")! Bang -> Nuoc."),
                    ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
            // Unfreeze any entity standing on the now-melted cell
            if (human.hp > 0 && human.pos == hit_pos && human.is_frozen) {
                human.is_frozen = false;
                add_log(tr("[ICE] Molotov melted ice under Human! Unfrozen.",
                           "[BANG] Bom xang tan bang duoi chan Nguoi! Giai bang."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
            }
            for (auto& z : zombies) {
                if (z->hp > 0 && z->pos == hit_pos && z->is_frozen) {
                    z->is_frozen = false;
                    add_log(tr("[ICE] Molotov melted ice under " + z->name + "! Unfrozen.",
                               "[BANG] Bom xang tan bang duoi chan " + z->name + "! Giai bang."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                }
            }
            // Heat also melts adjacent ice cells
            melt_adjacent_ice(hit_pos.x, hit_pos.y);
        } else if (grid[hit_pos.x][hit_pos.y] == Terrain::Fire) {
            // Molotov lands on existing fire — reset the burn duration
            for (auto& fc : fire_cells) {
                if (fc.pos.x == hit_pos.x && fc.pos.y == hit_pos.y) {
                    fc.duration = GameConstants::Weapons::MOLOTOV_FIRE_DURATION;
                    break;
                }
            }
            add_log(tr("[FIRE] Molotov reignites fire at (" + std::to_string(hit_pos.x + 1) + ", " + std::to_string(hit_pos.y + 1) + ")! Burn duration reset.",
                       "[FIRE] Bom xang nhom lai lua tai (" + std::to_string(hit_pos.x + 1) + ", " + std::to_string(hit_pos.y + 1) + ")! Thoi gian chay duoc dat lai."),
                    ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
            // Heat from molotov melts adjacent ice cells
            melt_adjacent_ice(hit_pos.x, hit_pos.y);
        } else if (grid[hit_pos.x][hit_pos.y] == Terrain::Dirt || grid[hit_pos.x][hit_pos.y] == Terrain::Forest) {
            // Check if a frozen entity is on the landing cell — if so, no fire spread
            bool frozen_entity_on_cell = false;
            if (human.hp > 0 && human.pos == hit_pos && human.is_frozen) frozen_entity_on_cell = true;
            if (!frozen_entity_on_cell) {
                for (const auto& z : zombies) {
                    if (z->hp > 0 && z->pos == hit_pos && z->is_frozen) { frozen_entity_on_cell = true; break; }
                }
            }
            if (frozen_entity_on_cell) {
                // Unfreeze the entity but no fire
                if (human.hp > 0 && human.pos == hit_pos && human.is_frozen) {
                    human.is_frozen = false;
                    add_log(tr("[ICE] Molotov heat melted the ice around Human! Unfrozen, no fire spread.",
                               "[BANG] Nhiet bom xang tan bang quanh Nguoi! Giai bang, khong lan lua."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                }
                for (auto& z : zombies) {
                    if (z->hp > 0 && z->pos == hit_pos && z->is_frozen) {
                        z->is_frozen = false;
                        add_log(tr("[ICE] Molotov heat melted the ice around " + z->name + "! Unfrozen, no fire spread.",
                                   "[BANG] Nhiet bom xang tan bang quanh " + z->name + "! Giai bang, khong lan lua."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                    }
                }
            } else {
                set_cell_on_fire(hit_pos.x, hit_pos.y, GameConstants::Weapons::MOLOTOV_FIRE_DURATION);
                add_log("[RADIO] Fire spreads at (" + std::to_string(hit_pos.x + 1) + ", " + std::to_string(hit_pos.y + 1) + "). Keep distance!", ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
            }
            // Heat from fire/molotov melts adjacent ice cells regardless
            melt_adjacent_ice(hit_pos.x, hit_pos.y);
        }
        check_fire_interactions();
    } else if (input_mode == InputMode::TargetWarpBolt) {
        // handled separately via handle_warp_bolt (direction-based, not click-based)
        return;
    }
    input_mode = InputMode::MoveMode; 
    check_victory_conditions(); 
}


void GameState::handle_warp_bolt(int dx, int dy) {
    if (human.warp_ammo <= 0) { input_mode = InputMode::MoveMode; return; }
    if (human.stamina < GameConstants::Weapons::WARP_BOLT_STAMINA_COST || (dx == 0 && dy == 0)) return;
    human.warp_ammo--;
    human.stamina -= GameConstants::Weapons::WARP_BOLT_STAMINA_COST;
    execute_warp_bolt(VisualFX::HumanActor,dx,dy);
    input_mode = InputMode::MoveMode;
}
void GameState::execute_warp_bolt(int actor,int dx,int dy) {
    const bool isHuman=actor==VisualFX::HumanActor;
    if((!dx&&!dy)||(!isHuman&&(actor<0||size_t(actor)>=zombies.size())))return;
    if(!isHuman&&(zombies[actor]->hp<=0||zombies[actor]->warp_ammo<=0))return;

    kills_this_turn = 0;
    pending_multikill_banner.clear();
    for (auto& z : zombies) if (z->hp > 0) z->kill_counted = false;

    if(!isHuman)--zombies[actor]->warp_ammo;
    sfx("warp_bolt");

    Position origin = isHuman?human.pos:zombies[actor]->pos;
    Position dest = origin;
    for (int step = 1; ; ++step) {
        int nx = origin.x + dx * step;
        int ny = origin.y + dy * step;
        if (nx < 0 || nx >= width || ny < 0 || ny >= height) break;
        if (grid[nx][ny] == Terrain::Wall) break;
        dest = {nx, ny};
    }

    if(isHuman)add_log(tr("[WARP] Human fires a Warp Bolt into the void...",
               "[WARP] Human ban mot vien dan xuyen khong gian..."),
            ImVec4(0.6f, 0.3f, 1.0f, 1.0f));
    else add_log("[WARP] "+zombies[actor]->name+" fires a Warp Bolt!",ImVec4(.6f,.3f,1,1));

    active_fx.type = FXType::WarpBolt;
    active_fx.visual_actor = actor;
    active_fx.visual_target = VisualFX::NoActor;
    active_fx.visual_damage = 0;
    active_fx.visual_origin = origin;
    active_fx.visual_direction = Position{dx,dy};
    active_fx.visual_grenade = static_cast<size_t>(-1);
    active_fx.timer = GameConstants::Timing::FX_WARP_DURATION;
    active_fx.max_duration = GameConstants::Timing::FX_WARP_DURATION;
    active_fx.cx = origin.x; active_fx.cy = origin.y;
    active_fx.blast_cells = {origin, dest};
    active_fx.start_p = getCellCenter(origin.x, origin.y, GameConstants::Presentation::CELL_SIZE, GameConstants::Presentation::BOARD_OFFSET);
    active_fx.end_p   = getCellCenter(dest.x,   dest.y,   GameConstants::Presentation::CELL_SIZE, GameConstants::Presentation::BOARD_OFFSET);
    active_fx.warp_origin_before = origin;
    active_fx.warp_dest_before = dest;

    if (dest == origin) {
        // Self-collapse: instant death
        if(isHuman)add_log(tr("[WARP] The rift collapses on itself! Human is torn apart by the singularity!",
                   "[WARP] Ho khong gian sup do tai cho! Human bi ho den nuot chung!"),
                ImVec4(1.0f, 0.1f, 0.1f, 1.0f));
        if(isHuman){record_damage+=std::max(0,human.hp);if(human.hp>0)sfx("human_death");human.hp=0;game_over=true;}
        else {if(zombies[actor]->hp>0)sfx("zombie_death");zombies[actor]->hp=0;check_victory_conditions();}
        input_mode = InputMode::MoveMode;
        return;
    }

    // Swap terrain
    std::swap(grid[origin.x][origin.y], grid[dest.x][dest.y]);

    // Swap mine/mine_deactivated (vector<bool> requires manual swap, not std::swap)
    {
        bool tmp = mine_grid[origin.x][origin.y];
        mine_grid[origin.x][origin.y] = mine_grid[dest.x][dest.y];
        mine_grid[dest.x][dest.y] = tmp;

        bool tmp2 = mine_deactivated[origin.x][origin.y];
        mine_deactivated[origin.x][origin.y] = mine_deactivated[dest.x][dest.y];
        mine_deactivated[dest.x][dest.y] = tmp2;
    }

    for(auto& z:zombies)for(auto& known:z->planted_mines){
        if(known==origin)known=dest;else if(known==dest)known=origin;
    }

    // Swap Human position
    if(human.pos==origin)human.pos=dest;
    else if(human.pos==dest)human.pos=origin;

    // Swap zombies located at either cell
    for (auto& z : zombies) {
        if (z->hp <= 0) continue;
        if (z->pos == origin) z->pos = dest;
        else if (z->pos == dest) z->pos = origin;
    }

    // Swap grenades
    for (auto& g : active_grenades) {
        if (!g.active) continue;
        if (g.pos == origin) g.pos = dest;
        else if (g.pos == dest) g.pos = origin;
    }

    // Swap loot drops
    for (auto& ld : loot_drops) {
        if (ld.pos == origin) ld.pos = dest;
        else if (ld.pos == dest) ld.pos = origin;
    }

    add_log(tr("[WARP] Singularity collapses! (" + std::to_string(origin.x+1) + "," + std::to_string(origin.y+1) +
               ") <-> (" + std::to_string(dest.x+1) + "," + std::to_string(dest.y+1) + ") swapped instantly!",
               "[WARP] Ho khong gian sup do! (" + std::to_string(origin.x+1) + "," + std::to_string(origin.y+1) +
               ") <-> (" + std::to_string(dest.x+1) + "," + std::to_string(dest.y+1) + ") da hoan doi!"),
            ImVec4(0.6f, 0.3f, 1.0f, 1.0f));

    // Queue rift damage — applied after WarpBolt FX animation finishes
    // All living actors at either swapped endpoint are affected.
    pending_warp_damage_positions.clear();
    if(human.pos==dest||human.pos==origin)pending_warp_damage_positions.push_back(human.pos);
    for (const auto& z : zombies) {
        if (z->hp <= 0) continue;
        if ((z->pos == dest || z->pos == origin) &&
            std::find(pending_warp_damage_positions.begin(),pending_warp_damage_positions.end(),z->pos)==pending_warp_damage_positions.end())
            pending_warp_damage_positions.push_back(z->pos);
    }

    check_fire_interactions();
    check_mine_interactions();
    input_mode = InputMode::MoveMode;
    check_victory_conditions();
}
