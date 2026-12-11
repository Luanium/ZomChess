#include "GameStateModule.h"

void GameState::zombie_single_step(size_t idx) { 
    if (game_over || game_won) return; 
    auto& zom = zombies[idx]; 
    if (zom->is_paralyzed) return;
    // Frozen: skip action — handled by update_zombie_logic which counts down turns
    if (zom->is_frozen) return;

    // Clever Zombie: attempt a weapon action before moving (returns true if weapon was used)
    if (zom->type == ZombieType::Clever) {
        if (clever_zombie_use_weapon(idx)) {
            // Weapon was used — skip movement this substep but still allow attack if adjacent
            clever_zombie_check_loot_pickup(idx);
            return;
        }
    }

    // Corruptor Zombie: on its first substep, scan 4 orthogonal neighbours for
    // non-frozen loot. If any found, convert one Corruptor per affected tile
    // (regardless of how many loot items stack there) and skip movement.
    // Tiles occupied by another living zombie are excluded.
    // Newly spawned Corruptors are appended to the end of zombies[] and will
    // not act until the next zombie phase.
    if (zom->type == ZombieType::Corruptor && active_zombie_substep == 0) {
        const int orth[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
        // Collect distinct tiles that have loot AND are not occupied by a living zombie
        std::vector<Position> tiles_to_corrupt;
        for (const auto& d : orth) {
            int nx = zom->pos.x + d[0];
            int ny = zom->pos.y + d[1];
            if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;
            Position npos{nx, ny};
            // Exclude tile if any living zombie is standing on it
            bool zombie_present = false;
            for (size_t k = 0; k < zombies.size(); ++k) {
                if (k != idx && zombies[k]->hp > 0 && zombies[k]->pos == npos) {
                    zombie_present = true; break;
                }
            }
            if (zombie_present) continue;
            bool has_loot = false;
            for (const auto& ld : loot_drops) {
                if (ld.pos == npos && !ld.frozen_under_ice) { has_loot = true; break; }
            }
            if (has_loot) tiles_to_corrupt.push_back(npos);
        }
        if (!tiles_to_corrupt.empty()) {
            for (const Position& tile : tiles_to_corrupt) {
                // Remove ALL loot on this tile
                loot_drops.erase(
                    std::remove_if(loot_drops.begin(), loot_drops.end(),
                        [&](const LootDrop& ld) { return ld.pos == tile && !ld.frozen_under_ice; }),
                    loot_drops.end());
                // Spawn exactly one Corruptor on this tile (if not blocked)
                if (grid[tile.x][tile.y] == Terrain::Wall) continue;
                bool occupied = (tile == human.pos);
                if (!occupied) {
                    for (const auto& oz : zombies) {
                        if (oz->hp > 0 && oz->pos == tile) { occupied = true; break; }
                    }
                }
                if (!occupied) {
                    zombies.push_back(std::make_unique<CorruptorZombie>(
                        tile, GameConstants::Zombies::BASE_HP_CORRUPTOR,
                        "Corruptor", ZombieType::Corruptor));
                    add_log("[CORRUPT] Loot at (" + std::to_string(tile.x+1) + "," +
                            std::to_string(tile.y+1) + ") corrupted into a new Corruptor!",
                            ImVec4(0.5f, 0.9f, 0.3f, 1.0f));
                }
            }
            // Skip movement — corruption is the turn action
            check_fire_interactions();
            return;
        }
    }

    const Position old_pos = zom->pos;
    if(zom->type==ZombieType::Clever)
        std::erase_if(zom->planted_mines,[&](Position p){return !mine_grid[p.x][p.y];});
    const auto occupied = [&](Position candidate) {
        if(zom->type==ZombieType::Clever&&mine_grid[candidate.x][candidate.y]&&!mine_deactivated[candidate.x][candidate.y]&&
           std::find(zom->planted_mines.begin(),zom->planted_mines.end(),candidate)!=zom->planted_mines.end())return true;
        for(size_t other=0;other<zombies.size();++other)
            if(other!=idx && zombies[other]->hp>0 && zombies[other]->pos==candidate)return true;
        return false;
    };
    const bool canAttackHere = grid[old_pos.x][old_pos.y]!=Terrain::Water ||
                               zom->type==ZombieType::Fast;
    scent_field.refresh(grid,width,height,human.pos,baits);
    zom->pos=ai::followScent(zom->scent,old_pos,human.pos,grid,width,height,
                           active_zombie_substep==0,canAttackHere,occupied,rng,&scent_field);
    {
        std::erase(baits,zom->pos);
        if (mine_grid[zom->pos.x][zom->pos.y] && !mine_deactivated[zom->pos.x][zom->pos.y]) { 
            mine_grid[zom->pos.x][zom->pos.y] = false; 
            add_log("[RADIO] Zombie #" + std::to_string(idx + 1) + " stepped on a mine. Stand by for detonation!", ImVec4(1.0f, 0.38f, 0.22f, 1.0f));
            queue_explosion(zom->pos.x, zom->pos.y); 
        }
        // Ice slide check for zombie — only if it actually moved and is still alive
        if (zom->hp > 0 && grid[zom->pos.x][zom->pos.y] == Terrain::Ice) {
            int move_dx = zom->pos.x - old_pos.x;
            int move_dy = zom->pos.y - old_pos.y;
            if (move_dx != 0 || move_dy != 0) {
                bool stun = false;
                try_ice_slide(false, idx, move_dx, move_dy, stun);
                std::erase(baits,zom->pos);
                if (stun) {
                    // Force the end of zombie's turn
                    active_zombie_idx++;
                    active_zombie_substep = 0;
                }
                // try_ice_slide already calls check_fire_interactions + check_mine_interactions
                // Clever Zombie: pick up loot after sliding
                if (zom->type == ZombieType::Clever) clever_zombie_check_loot_pickup(idx);
                return;
            }
        }
        // Clever Zombie: pick up loot after moving
        if (zom->type == ZombieType::Clever) clever_zombie_check_loot_pickup(idx);
    }
    check_fire_interactions();
}

void GameState::start_zombie_phase() {
    if (game_over || game_won) return;

    // Human's turn ends — dismiss any pending multikill banner immediately
    pending_multikill_banner.clear();
    // (active multikill_banner keeps ticking naturally via the timer)
    
    if (human.is_paralyzed) {
        human.is_paralyzed = false;
        human.stamina = 0;
    }

    // Burning persists until extinguished by Water tile or heavy rain.
    // At end of human turn, if still burning, take 1 HP damage (burning is NOT cleared).
    if (human.is_burning) {
        { const int oldHp=human.hp; human.hp = std::max(0, human.hp - GameConstants::TerrainPenalties::BURN_DAMAGE); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
        floating_texts.push_back({human.pos, -GameConstants::TerrainPenalties::BURN_DAMAGE, 1.0f, 1.0f});
        add_log("[FIRE] Human suffered 1 Burn Damage!", ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
    }
    
    for (auto it = fire_cells.begin(); it != fire_cells.end(); ) {
        if (it->duration <= 0) {
            if (grid[it->pos.x][it->pos.y] == Terrain::Fire) grid[it->pos.x][it->pos.y] = Terrain::Dirt;
            it = fire_cells.erase(it);
        } else {
            it->duration--;
            ++it;
        }
    }
    check_victory_conditions();
    if (game_over || game_won) return;
    
    // Fire spreads once at the START of zombie phase (after human turn ends)
    propagate_gradual_forest_fire();


    resolve_airstrike(0); resolve_airstrike(3);
    if(sfx_enabled) sfx("turn_end");
    phase = TurnPhase::ZombieAnimating; 
    active_zombie_idx = 0; 
    active_zombie_substep = 0; 
    zombie_action_timer = 0.0f;
    reflex_eligible.clear();
    for (const auto& z : zombies) reflex_eligible.push_back(std::max(std::abs(z->pos.x-human.pos.x),std::abs(z->pos.y-human.pos.y))>1);
    zombie_phase_count = zombies.size(); // only zombies alive NOW act this phase
}

void GameState::update_zombie_logic(float dt) { 
    // Update terrain transitions (purely visual, always runs)
    for (auto it = terrain_transitions.begin(); it != terrain_transitions.end();) {
        it->timer += dt;
        if (it->timer >= it->max_duration) {
            it = terrain_transitions.erase(it);
        } else {
            ++it;
        }
    }
    
    // Update ice slide animation (purely visual — logical position already at destination)
    if (ice_slide_animation.active) {
        ice_slide_animation.step_timer += dt;
        if (ice_slide_animation.step_timer >= ice_slide_animation.step_duration) {
            ice_slide_animation.step_timer = 0.0f;
            ice_slide_animation.current_step++;
            if (ice_slide_animation.current_step >= (int)ice_slide_animation.path.size()) {
                ice_slide_animation.active = false;
            }
        }
        // Don't return — let zombie phase logic continue normally
        // The visual position is overridden in rendering based on ice_slide_animation
    }

    if (phase != TurnPhase::ZombieAnimating || active_fx.type != FXType::None || !attack_animations.empty() || ice_slide_animation.active) return; 
    
    if (active_zombie_idx >= zombie_phase_count) { 
        if (active_zombie_substep == 0) {
            // Burning is now applied per-zombie at the end of each individual turn.
            
            // Fire spreads once after ALL zombies have finished their turns
            propagate_gradual_forest_fire();

            // Zombie grenades are detonated only at the start of their owner's next turn.
            if (active_fx.type != FXType::None || !attack_animations.empty()) {
                active_zombie_substep = 1; // Wait for the detonated explosion / fire animations to finish
                return;
            }
        }
        
        if(resolve_airstrike(1)) {active_zombie_substep=1;return;}
        if(!active_config.enable_environment && resolve_airstrike(2)) {active_zombie_substep=1;return;}
        active_zombie_substep = 0; // Reset substep
        check_victory_conditions();
        if (!game_over && !game_won) {
            if (active_config.enable_environment) start_environment_phase();
            else finish_environment_phase();
        }
        return; 
    } 
    auto& zom = zombies[active_zombie_idx]; 
    if (zom->hp <= 0 || game_over) { 
        active_zombie_idx++; active_zombie_substep = 0; return; 
    } 
    if (zom->is_paralyzed) {
        add_log("[SHOCK] " + zom->name + " is paralyzed and loses this action.", ImVec4(0.45f, 0.9f, 1.0f, 1.0f));
        zom->is_paralyzed = false;
        // Apply burn damage only if no extra turn is pending
        if (!zom->extra_turn && zom->is_burning) {
            { const int oldHp=zom->hp; zom->hp -= GameConstants::TerrainPenalties::BURN_DAMAGE; if(oldHp>0 && zom->hp<oldHp) sfx(zom->hp<=0?"zombie_death":"zombie_hurt"); }
            floating_texts.push_back({zom->pos, -GameConstants::TerrainPenalties::BURN_DAMAGE, 1.0f, 1.0f});
            add_log("[FIRE] " + zom->name + " suffered 1 Burn Damage!", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
            if (zom->hp <= 0 && zom->type == ZombieType::Exploding) queue_explosion(zom->pos.x, zom->pos.y, true);
        }
        active_zombie_idx++;
        active_zombie_substep = 0;
        return;
    }
    if (zom->is_frozen) {
        // Frozen zombies can still attack if human is adjacent, but cannot move.
        // Corruptors additionally retain their loot-corruption ability while frozen.
        int dx = std::abs(zom->pos.x - human.pos.x);
        int dy = std::abs(zom->pos.y - human.pos.y);
        bool human_adjacent = (dx <= 1 && dy <= 1 && (dx != 0 || dy != 0) && human.hp > 0);

        if (human_adjacent) {
            // Attack takes priority — same path as all other frozen zombies
            if (!zom->pending_attack) {
                zom->pending_attack = true;
                zombie_action_timer = 0.0f;
            }
            // Fall through to pending_attack timer block below
        } else if (zom->type == ZombieType::Corruptor) {
            // Corruptor: try to corrupt neighbouring loot even while frozen
            const int orth[4][2] = {{1,0},{-1,0},{0,1},{0,-1}};
            std::vector<Position> tiles_to_corrupt;
            for (const auto& d : orth) {
                int nx = zom->pos.x + d[0];
                int ny = zom->pos.y + d[1];
                if (nx < 0 || nx >= width || ny < 0 || ny >= height) continue;
                Position npos{nx, ny};
                bool zombie_present = false;
                for (size_t k = 0; k < zombies.size(); ++k) {
                    if (k != active_zombie_idx && zombies[k]->hp > 0 && zombies[k]->pos == npos) {
                        zombie_present = true; break;
                    }
                }
                if (zombie_present) continue;
                bool has_loot = false;
                for (const auto& ld : loot_drops) {
                    if (ld.pos == npos && !ld.frozen_under_ice) { has_loot = true; break; }
                }
                if (has_loot) tiles_to_corrupt.push_back(npos);
            }
            if (!tiles_to_corrupt.empty()) {
                for (const Position& tile : tiles_to_corrupt) {
                    loot_drops.erase(
                        std::remove_if(loot_drops.begin(), loot_drops.end(),
                            [&](const LootDrop& ld) { return ld.pos == tile && !ld.frozen_under_ice; }),
                        loot_drops.end());
                    if (grid[tile.x][tile.y] == Terrain::Wall) continue;
                    bool occupied = (tile == human.pos);
                    if (!occupied) {
                        for (const auto& oz : zombies) {
                            if (oz->hp > 0 && oz->pos == tile) { occupied = true; break; }
                        }
                    }
                    if (!occupied) {
                        zombies.push_back(std::make_unique<CorruptorZombie>(
                            tile, GameConstants::Zombies::BASE_HP_CORRUPTOR,
                            "Corruptor", ZombieType::Corruptor));
                        add_log("[CORRUPT] Frozen Corruptor corrupts loot at (" +
                                std::to_string(tile.x+1) + "," + std::to_string(tile.y+1) + ")!",
                                ImVec4(0.3f, 0.85f, 0.95f, 1.0f));
                    }
                }
                check_fire_interactions();
                active_zombie_idx++;
                active_zombie_substep = 0;
                return;
            } else {
                // Nothing to corrupt and human not adjacent — frozen, does nothing
                add_log(tr("[ICE] " + zom->name + " is frozen solid and cannot move! (Frozen until ice melts)",
                           "[BANG] " + zom->name + " bi dong cung va khong the di chuyen! (Dong bang den khi bang tan)"), ImVec4(0.6f, 0.8f, 1.0f, 1.0f));
                if (!zom->extra_turn && zom->is_burning) {
                    { const int oldHp=zom->hp; zom->hp -= GameConstants::TerrainPenalties::BURN_DAMAGE; if(oldHp>0 && zom->hp<oldHp) sfx(zom->hp<=0?"zombie_death":"zombie_hurt"); }
                    floating_texts.push_back({zom->pos, -GameConstants::TerrainPenalties::BURN_DAMAGE, 1.0f, 1.0f});
                    add_log("[FIRE] " + zom->name + " suffered 1 Burn Damage!", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                    if (zom->hp <= 0 && zom->type == ZombieType::Exploding) queue_explosion(zom->pos.x, zom->pos.y, true);
                }
                active_zombie_idx++;
                active_zombie_substep = 0;
                return;
            }
        } else {
            add_log(tr("[ICE] " + zom->name + " is frozen solid and cannot move! (Frozen until ice melts)",
                       "[BANG] " + zom->name + " bi dong cung va khong the di chuyen! (Dong bang den khi bang tan)"), ImVec4(0.6f, 0.8f, 1.0f, 1.0f));
            // Apply burn damage only if no extra turn is pending
            if (!zom->extra_turn && zom->is_burning) {
                { const int oldHp=zom->hp; zom->hp -= GameConstants::TerrainPenalties::BURN_DAMAGE; if(oldHp>0 && zom->hp<oldHp) sfx(zom->hp<=0?"zombie_death":"zombie_hurt"); }
                floating_texts.push_back({zom->pos, -GameConstants::TerrainPenalties::BURN_DAMAGE, 1.0f, 1.0f});
                add_log("[FIRE] " + zom->name + " suffered 1 Burn Damage!", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                if (zom->hp <= 0 && zom->type == ZombieType::Exploding) queue_explosion(zom->pos.x, zom->pos.y, true);
            }
            active_zombie_idx++;
            active_zombie_substep = 0;
            return;
        }
    }
    zombie_action_timer += dt;
    if (zom->pending_attack) {
        if (zombie_action_timer >= GameConstants::Timing::ZOMBIE_ATTACK_DELAY) { // Delay before attack
            zombie_action_timer = 0.0f;
            zom->pending_attack = false;
            
            // Re-verify they are still adjacent and human is alive
            int dx = std::abs(zom->pos.x - human.pos.x);
            int dy = std::abs(zom->pos.y - human.pos.y);
            if (human.hp > 0 && zom->hp > 0 && dx <= 1 && dy <= 1 && (dx != 0 || dy != 0)) {
                if (reflex_enabled && !human.is_paralyzed && human.stamina >= GameConstants::Weapons::KNIFE_STAMINA_COST &&
                    active_zombie_idx < reflex_eligible.size() && reflex_eligible[active_zombie_idx]) {
                    reflex_eligible[active_zombie_idx] = false;
                    human.stamina -= GameConstants::Weapons::KNIFE_STAMINA_COST;
                    { const int oldHp=zom->hp; zom->hp -= GameConstants::Weapons::KNIFE_DAMAGE; if(oldHp>0 && zom->hp<oldHp) sfx(zom->hp<=0?"zombie_death":"zombie_hurt"); }
                    add_log("[REFLEX] Human stabs " + zom->name + " before its attack!", ImVec4(0.9f,0.9f,0.3f,1));
                    floating_texts.push_back({zom->pos,-GameConstants::Weapons::KNIFE_DAMAGE,1,1});
                    if (zom->hp <= 0) {
                        if (zom->type == ZombieType::Exploding) queue_explosion(zom->pos.x,zom->pos.y,true);
                        active_zombie_idx++; active_zombie_substep=0;
                        check_victory_conditions();
                        return;
                    }
                    zom->pending_attack=true;
                    VisualFX stab;
                    stab.type=FXType::Knife;
                    stab.cx=zom->pos.x; stab.cy=zom->pos.y;
                    stab.timer=stab.max_duration=GameConstants::Timing::FX_BITE_DURATION;
                    stab.visual_actor=VisualFX::HumanActor;
                    stab.visual_origin=human.pos;
                    stab.visual_direction={zom->pos.x-human.pos.x,zom->pos.y-human.pos.y};
                    stab.visual_target=static_cast<int>(active_zombie_idx);
                    stab.visual_damage=GameConstants::Weapons::KNIFE_DAMAGE;
                    attack_animations.push_back(stab);
                    return;
                }
                int dmg = 0;
                VisualFX atk_fx;
                atk_fx.cx = human.pos.x;
                atk_fx.cy = human.pos.y;
                atk_fx.timer = GameConstants::Timing::FX_BITE_DURATION;
                atk_fx.max_duration = GameConstants::Timing::FX_BITE_DURATION;

                bool in_water = (grid[zom->pos.x][zom->pos.y] == Terrain::Water);
                if (dx + dy == 1) { // Orthogonal -> Bite
                    dmg = in_water ? GameConstants::Zombies::BITE_WATER_DAMAGE : GameConstants::Zombies::BITE_DAMAGE;
                    atk_fx.type = FXType::Bite;
                    sfx("zombie_bite");
                    if (in_water) {
                        add_log("-> " + zom->name + " BITES human sluggishly in water! -" + std::to_string(GameConstants::Zombies::BITE_WATER_DAMAGE) + " HP.", ImVec4(0.9f, 0.4f, 0.4f, 1.0f));
                    } else {
                        add_log("-> " + zom->name + " BITES human! -" + std::to_string(GameConstants::Zombies::BITE_DAMAGE) + " HP.", ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
                    }
                } else { // Diagonal -> Scratch
                    dmg = in_water ? GameConstants::Zombies::SCRATCH_WATER_DAMAGE : GameConstants::Zombies::SCRATCH_DAMAGE;
                    atk_fx.type = FXType::Scratch;
                    sfx("zombie_scratch");
                    if (in_water) {
                        add_log("-> " + zom->name + " tries to SCRATCH human but flails harmlessly in water! " + std::to_string(GameConstants::Zombies::SCRATCH_WATER_DAMAGE) + " HP.", ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
                    } else {
                        add_log("-> " + zom->name + " SCRATCHES human! -" + std::to_string(GameConstants::Zombies::SCRATCH_DAMAGE) + " HP.", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                    }
                }
                
                { const int oldHp=human.hp; human.hp = std::max(0, human.hp - dmg); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }

                floating_texts.push_back({human.pos, -dmg, 1.0f, 1.0f});
                atk_fx.visual_actor = static_cast<int>(active_zombie_idx);
                atk_fx.visual_origin = zom->pos;
                atk_fx.visual_direction = {human.pos.x-zom->pos.x,human.pos.y-zom->pos.y};
                atk_fx.visual_target = VisualFX::HumanActor;
                atk_fx.visual_damage = dmg;
                attack_animations.push_back(atk_fx);

                if (zom->type == ZombieType::Vampire && dmg > 0) {
                    zom->hp += dmg*GameConstants::Zombies::VAMPIRE_HEAL_PER_DAMAGE;
                    floating_texts.push_back({zom->pos, dmg, 1.0f, 1.0f});
                }
                if (zom->type == ZombieType::Sick) {
                    if (dx + dy == 1) { // Orthogonal -> Bite
                        int turns_left = std::max(0, turn_limit - current_turn);
                        int halved_left = turns_left / GameConstants::Zombies::INFECTION_TURN_DIVISOR;
                        turn_limit = current_turn + halved_left;
                        add_log("-> Infection! Remaining turns halved (" + std::to_string(turns_left) + " -> " + std::to_string(halved_left) + ") & -1 Stamina next turn.", ImVec4(0.82f, 0.93f, 0.24f, 1.0f));
                        human_sick_stamina_penalty = true;
                    }
                }
                check_victory_conditions();
            }
            // Apply burn damage only if no extra turn is pending
            if (zom->hp > 0 && !zom->extra_turn && zom->is_burning) {
                { const int oldHp=zom->hp; zom->hp -= GameConstants::TerrainPenalties::BURN_DAMAGE; if(oldHp>0 && zom->hp<oldHp) sfx(zom->hp<=0?"zombie_death":"zombie_hurt"); }
                floating_texts.push_back({zom->pos, -GameConstants::TerrainPenalties::BURN_DAMAGE, 1.0f, 1.0f});
                add_log("[FIRE] " + zom->name + " suffered 1 Burn Damage!", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                if (zom->hp <= 0 && zom->type == ZombieType::Exploding) queue_explosion(zom->pos.x, zom->pos.y, true);
                check_victory_conditions();
            }
            active_zombie_idx++;
            active_zombie_substep = 0;
        }
        return;
    }

    if (zombie_action_timer >= std::max(GameConstants::Timing::MIN_ZOMBIE_STEP_DELAY, ZOMBIE_STEP_DELAY)) { 
        zombie_action_timer = 0.0f; 
        
        // Detonate any grenade thrown by this zombie at the start of its first substep
        if (active_zombie_substep == 0) {
            bool grenade_exploded = false;
            active_grenades.erase(std::remove_if(active_grenades.begin(), active_grenades.end(),
                [&](GrenadeTimer& g) {
                    if (!g.active || g.thrown_by_human || g.frozen_under_ice) return false;
                    if (g.owner_zombie_idx != active_zombie_idx) return false;
                    if (g.last_fuse_turn == current_turn) return false;
                    g.last_fuse_turn = current_turn;
                    if (--g.turns_left > 0) return false;
                    add_log("-> " + zom->name + " grenade detonates!", ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
                    queue_explosion(g.pos.x, g.pos.y);
                    grenade_exploded = true;
                    return true;
                }), active_grenades.end());
            if (grenade_exploded) return; // wait for explosion animation
        }

        size_t old_idx = active_zombie_idx;
        zombie_single_step(active_zombie_idx); 

        if (game_over || game_won) return;
        
        if (zom->hp <= 0) {
            if (active_zombie_idx == old_idx) { // Ensure we don't skip a zombie if it already advanced
                active_zombie_idx++; active_zombie_substep = 0; 
            }
            return;
        }
        
        if (active_zombie_idx != old_idx) {
            // Zombie turn ended from stun or max moves inside zombie_single_step
            return;
        }
        
        if (zom->hp > 0) { 
            int dx = std::abs(zom->pos.x - human.pos.x);
            int dy = std::abs(zom->pos.y - human.pos.y);

            bool in_water = (grid[zom->pos.x][zom->pos.y] == Terrain::Water);
            bool is_fast  = (zom->type == ZombieType::Fast);

            // Non-fast zombies that just moved into Water cannot attack this step — end turn immediately
            if (in_water && !is_fast) {
                active_zombie_substep++;
                int max_moves = zom->getMovesPerTurn();
                if (active_zombie_substep >= max_moves) {
                    if (zom->extra_turn) {
                        zom->extra_turn = false;
                        active_zombie_substep = 0;
                        zombie_action_timer = 0.0f;
                        add_log("-> " + zom->name + " takes an extra turn!", ImVec4(0.4f, 0.9f, 1.0f, 1.0f));
                    } else {
                        if (zom->hp > 0 && zom->is_burning) {
                            { const int oldHp=zom->hp; zom->hp -= GameConstants::TerrainPenalties::BURN_DAMAGE; if(oldHp>0 && zom->hp<oldHp) sfx(zom->hp<=0?"zombie_death":"zombie_hurt"); }
                            floating_texts.push_back({zom->pos, -GameConstants::TerrainPenalties::BURN_DAMAGE, 1.0f, 1.0f});
                            add_log("[FIRE] " + zom->name + " suffered 1 Burn Damage!", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                            if (zom->hp <= 0 && zom->type == ZombieType::Exploding) queue_explosion(zom->pos.x, zom->pos.y, true);
                            check_victory_conditions();
                        }
                        active_zombie_idx++; active_zombie_substep = 0;
                    }
                }
                return;
            }
            
            if (dx <= 1 && dy <= 1 && (dx != 0 || dy != 0)) {
                zom->pending_attack = true;
                return; // Wait for timer to execute attack
            }
        } 
        active_zombie_substep++; 
        int max_moves = zom->getMovesPerTurn();
        if (grid[zom->pos.x][zom->pos.y] == Terrain::Water) {
            // Fast zombie: capped to 1 move in water (can still attack if adjacent, but turn ends after)
            if (max_moves > GameConstants::TerrainPenalties::WATER_MOVES_MAX_SPRINTER) max_moves = GameConstants::TerrainPenalties::WATER_MOVES_MAX_SPRINTER;
        }
        if (active_zombie_substep >= max_moves) {
            // Check for stamina-potion extra turn before advancing to the next zombie
            if (zom->extra_turn) {
                zom->extra_turn = false;
                active_zombie_substep = 0; // restart this zombie's turn from scratch
                zombie_action_timer = 0.0f;
                add_log("-> " + zom->name + " takes an extra turn!", ImVec4(0.4f, 0.9f, 1.0f, 1.0f));
            } else {
                // Apply burn damage — this is the final turn (no extra turn pending)
                if (zom->hp > 0 && zom->is_burning) {
                    { const int oldHp=zom->hp; zom->hp -= GameConstants::TerrainPenalties::BURN_DAMAGE; if(oldHp>0 && zom->hp<oldHp) sfx(zom->hp<=0?"zombie_death":"zombie_hurt"); }
                    floating_texts.push_back({zom->pos, -GameConstants::TerrainPenalties::BURN_DAMAGE, 1.0f, 1.0f});
                    add_log("[FIRE] " + zom->name + " suffered 1 Burn Damage!", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                    if (zom->hp <= 0 && zom->type == ZombieType::Exploding) queue_explosion(zom->pos.x, zom->pos.y, true);
                    check_victory_conditions();
                }
                active_zombie_idx++; active_zombie_substep = 0;
            }
        }
    } 
}

