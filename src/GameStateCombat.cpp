#include "GameStateModule.h"

void GameState::queue_explosion(int cx, int cy, bool is_zombie_exploding) { explosion_queue.push({cx, cy, is_zombie_exploding}); }

void GameState::execute_explosion_internal(int cx, int cy, bool is_zombie_exploding) { 
    add_log("[EXPLOSION] Detonated at (" + std::to_string(cx + 1) + ", " + std::to_string(cy + 1) + ")!", ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
    sfx("explosion");
    
    Terrain center_t = grid[cx][cy];
    int radius = is_zombie_exploding ? GameConstants::Weapons::GRENADE_ZOMBIE_RADIUS : GameConstants::Weapons::GRENADE_HUMAN_RADIUS;
    if (center_t == Terrain::Water) {
        radius = std::max(0, radius - GameConstants::Weapons::BLAST_WATER_RADIUS_REDUCTION);
    }

    active_fx.type = FXType::Explosion; 
    active_fx.timer = GameConstants::Timing::FX_EXPLOSION_DURATION; 
    active_fx.max_duration = GameConstants::Timing::FX_EXPLOSION_DURATION; 
    active_fx.blast_cells.clear(); 

    for (int dx = -radius; dx <= radius; ++dx) { 
        for (int dy = -radius; dy <= radius; ++dy) { 
            int nx = cx + dx, ny = cy + dy; 
            if (nx >= 0 && nx < width && ny >= 0 && ny < height) {
                int cell_dist = std::max(std::abs(dx), std::abs(dy));
                // Walls at exactly radius 1 are included (they will be destroyed).
                // Walls at radius 2 (outer ring) are excluded — they block but survive.
                if (grid[nx][ny] == Terrain::Wall && cell_dist > GameConstants::Weapons::BLAST_WALL_BREAK_RADIUS) continue;
                // Non-wall cells at any ring: skip if blocked by a wall along the ray
                if (grid[nx][ny] != Terrain::Wall && is_blocked_by_wall(Position{cx, cy}, Position{nx, ny})) continue;
                active_fx.blast_cells.push_back({nx, ny}); 
            }
        }
    }

    // Hủy loot trong vùng nổ
    destroy_loot_at_cells(active_fx.blast_cells);

    // Kích nổ mìn khác trong vùng nổ (Phản ứng dây chuyền)
    for (auto cell : active_fx.blast_cells) {
        if (mine_grid[cell.x][cell.y] && !mine_deactivated[cell.x][cell.y]) {
            mine_grid[cell.x][cell.y] = false;
            add_log("[RADIO] Secondary explosion! A mine was caught in the blast!", ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
            queue_explosion(cell.x, cell.y);
        }
    }

    auto get_entity_at = [&](Position p) -> std::pair<std::string, void*> {
        if (human.hp > 0 && human.pos == p) return {"human", &human};
        for (size_t i = 0; i < zombies.size(); ++i) {
            if (zombies[i]->hp > 0 && zombies[i]->pos == p) return {"zombie", zombies[i].get()};
        }
        return {"none", nullptr};
    };

    struct DamageEvent {
        bool is_human;
        size_t zombie_idx;
        int damage;
        bool has_push;
        Position push_target;
        bool push_blocked;
        std::string block_type; // "wall", "entity", "none"
        void* blocking_entity;
        bool is_blocking_entity_human;
        size_t blocking_zombie_idx;
    };

    std::vector<DamageEvent> events;

    // Check Human
    bool human_hit = false;
    for (auto cell : active_fx.blast_cells) {
        if (human.pos == cell) {
            human_hit = true;
            break;
        }
    }

    if (human_hit) {
        int dist = std::max(std::abs(human.pos.x - cx), std::abs(human.pos.y - cy));
        DamageEvent ev{true, 0, 0, false, {0,0}, false, "none", nullptr, false, 0};
        if (dist == 0) {
            ev.damage = GameConstants::Weapons::EXPLOSION_CENTER_DAMAGE;
        } else if (dist == 1) {
            ev.damage = GameConstants::Weapons::EXPLOSION_MID_DAMAGE;
            ev.has_push = true;
            int dx = human.pos.x - cx;
            int dy = human.pos.y - cy;
            ev.push_target = {human.pos.x + dx, human.pos.y + dy};
            
            if (ev.push_target.x < 0 || ev.push_target.x >= width || ev.push_target.y < 0 || ev.push_target.y >= height) {
                ev.push_blocked = true;
                ev.block_type = "wall";
            } else if (grid[ev.push_target.x][ev.push_target.y] == Terrain::Wall) {
                ev.push_blocked = true;
                ev.block_type = "wall";
            } else {
                auto [ent_type, ent_ptr] = get_entity_at(ev.push_target);
                if (ent_type != "none") {
                    ev.push_blocked = true;
                    ev.block_type = "entity";
                    ev.blocking_entity = ent_ptr;
                    ev.is_blocking_entity_human = (ent_type == "human");
                    if (ent_type == "zombie") {
                        for (size_t j = 0; j < zombies.size(); ++j) {
                            if (zombies[j].get() == ent_ptr) {
                                ev.blocking_zombie_idx = j;
                                break;
                            }
                        }
                    }
                }
            }
        } else {
            ev.damage = GameConstants::Weapons::EXPLOSION_OUTER_DAMAGE;
        }
        events.push_back(ev);
    }

    // Check Zombies
    for (size_t i = 0; i < zombies.size(); ++i) {
        auto& zom = zombies[i];
        if (zom->hp <= 0) continue;
        
        bool zom_hit = false;
        for (auto cell : active_fx.blast_cells) {
            if (zom->pos == cell) {
                zom_hit = true;
                break;
            }
        }
        
        if (zom_hit) {
            int dist = std::max(std::abs(zom->pos.x - cx), std::abs(zom->pos.y - cy));
            DamageEvent ev{false, i, 0, false, {0,0}, false, "none", nullptr, false, 0};
            if (dist == 0) {
                ev.damage = GameConstants::Weapons::EXPLOSION_CENTER_DAMAGE;
            } else if (dist == 1) {
                ev.damage = GameConstants::Weapons::EXPLOSION_MID_DAMAGE;
                ev.has_push = true;
                int dx = zom->pos.x - cx;
                int dy = zom->pos.y - cy;
                ev.push_target = {zom->pos.x + dx, zom->pos.y + dy};
                
                if (ev.push_target.x < 0 || ev.push_target.x >= width || ev.push_target.y < 0 || ev.push_target.y >= height) {
                    ev.push_blocked = true;
                    ev.block_type = "wall";
                } else if (grid[ev.push_target.x][ev.push_target.y] == Terrain::Wall) {
                    ev.push_blocked = true;
                    ev.block_type = "wall";
                } else {
                    auto [ent_type, ent_ptr] = get_entity_at(ev.push_target);
                    if (ent_type != "none") {
                        ev.push_blocked = true;
                        ev.block_type = "entity";
                        ev.blocking_entity = ent_ptr;
                        ev.is_blocking_entity_human = (ent_type == "human");
                        if (ent_type == "zombie") {
                            for (size_t j = 0; j < zombies.size(); ++j) {
                                if (zombies[j].get() == ent_ptr) {
                                    ev.blocking_zombie_idx = j;
                                    break;
                                }
                            }
                        }
                    }
                }
            } else {
                ev.damage = GameConstants::Weapons::EXPLOSION_OUTER_DAMAGE;
            }
            events.push_back(ev);
        }
    }

    std::vector<int> zombie_extra_damage(zombies.size(), 0);
    int human_extra_damage = 0;

    for (const auto& ev : events) {
        int final_damage = ev.damage;
        if (ev.has_push) {
            if (ev.push_blocked) {
                final_damage += GameConstants::Weapons::EXPLOSION_IMPACT_DAMAGE;
                add_log(ev.is_human ? "-> Human recoil blocked by obstacle! suffers +1 impact damage." 
                                   : "-> Zombie #" + std::to_string(ev.zombie_idx+1) + " recoil blocked! suffers +1 impact damage.", 
                        ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
                
                if (ev.block_type == "entity") {
                    if (ev.is_blocking_entity_human) {
                        human_extra_damage += GameConstants::Weapons::EXPLOSION_IMPACT_DAMAGE;
                        add_log("-> Blocking Human suffers 1 impact damage!", ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
                    } else {
                        zombie_extra_damage[ev.blocking_zombie_idx] += GameConstants::Weapons::EXPLOSION_IMPACT_DAMAGE;
                        add_log("-> Blocking Zombie #" + std::to_string(ev.blocking_zombie_idx+1) + " suffers 1 impact damage!", ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
                    }
                }
            } else {
                if (ev.is_human) {
                    human.pos = ev.push_target;
                    // Unfreeze entity when pushed by explosion
                    if (human.is_frozen) {
                        human.is_frozen = false;
                        add_log(tr("[ICE] Explosion blast unfroze Human!", "[BANG] Suc no giai bang Human!"), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                    }
                    add_log("-> Human is blown back by the blast!", ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
                    check_fire_interactions();
                    check_mine_interactions();
                } else {
                    zombies[ev.zombie_idx]->pos = ev.push_target;
                    // Unfreeze entity when pushed by explosion
                    if (zombies[ev.zombie_idx]->is_frozen) {
                        zombies[ev.zombie_idx]->is_frozen = false;
                        add_log(tr("[ICE] Explosion blast unfroze " + zombies[ev.zombie_idx]->name + "!",
                                   "[BANG] Suc no giai bang " + zombies[ev.zombie_idx]->name + "!"), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                    }
                    add_log("-> Zombie #" + std::to_string(ev.zombie_idx+1) + " is blown back by the blast!", ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
                    check_fire_interactions();
                }
            }
        }

        if (ev.is_human) {
            human_extra_damage += final_damage;
        } else {
            zombie_extra_damage[ev.zombie_idx] += final_damage;
        }
    }

    if (human_extra_damage > 0) {
        { const int oldHp=human.hp; human.hp = std::max(0, human.hp - human_extra_damage); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
        floating_texts.push_back({human.pos, -human_extra_damage, 1.0f, 1.0f});
        add_log("-> Human total explosion damage: -" + std::to_string(human_extra_damage) + " HP.", ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
    }

    std::vector<Position> chain_reactions;

    for (size_t i = 0; i < zombies.size(); ++i) {
        if (zombie_extra_damage[i] > 0 && zombies[i]->hp > 0) {
            { const int oldHp=zombies[i]->hp; zombies[i]->hp -= zombie_extra_damage[i]; if(oldHp>0 && zombies[i]->hp<oldHp) sfx(zombies[i]->hp<=0?"zombie_death":"zombie_hurt"); }
            floating_texts.push_back({zombies[i]->pos, -zombie_extra_damage[i], 1.0f, 1.0f});
            add_log("-> Zombie #" + std::to_string(i+1) + " total explosion damage: -" + std::to_string(zombie_extra_damage[i]) + " HP.", ImVec4(1.0f, 0.5f, 0.1f, 1.0f));
            
            if (zombies[i]->hp <= 0 && zombies[i]->type == ZombieType::Exploding) {
                chain_reactions.push_back(zombies[i]->pos);
            }
        }
    }

    // Destroy Wall tiles that are in the blast area (radius 1 only, if radius >= 1).
    // Walls at radius 2 are excluded from blast_cells and survive.
    // When radius == 0 (e.g. Exploding Zombie in Water), no walls are destroyed.
    for (const auto& cell : active_fx.blast_cells) {
        if (grid[cell.x][cell.y] == Terrain::Wall) {
            grid[cell.x][cell.y] = Terrain::Dirt;
            add_log("[EXPLOSION] Wall at (" + std::to_string(cell.x + 1) + ", " + std::to_string(cell.y + 1) + ") destroyed.", ImVec4(1.0f, 0.5f, 0.2f, 1.0f));
        }
    }

    // Ice cells in blast radius melt into water; unfreeze any entities standing on them
    int ice_melted = 0;
    std::vector<Position> explosion_melted_ice;
    std::vector<Position> deactivated_mines_reactivated;
    
    for (const auto& cell : active_fx.blast_cells) {
        if (grid[cell.x][cell.y] == Terrain::Ice) {
            grid[cell.x][cell.y] = Terrain::Water;
            ice_melted++;
            explosion_melted_ice.push_back(cell);
            
            // Check if there's a deactivated mine on this ice cell
            if (mine_grid[cell.x][cell.y] && mine_deactivated[cell.x][cell.y]) {
                mine_deactivated[cell.x][cell.y] = false;
                deactivated_mines_reactivated.push_back(cell);
                add_log(tr("[MINE] Mine at (" + std::to_string(cell.x + 1) + ", " + std::to_string(cell.y + 1) + ") reactivated by explosion melting ice!",
                           "[MIN] Mìn o (" + std::to_string(cell.x + 1) + ", " + std::to_string(cell.y + 1) + ") hoat dong lai do vu no!"),
                        ImVec4(1.0f, 0.5f, 0.2f, 1.0f));
            }
            
            // Unfreeze entities on this cell
            if (human.hp > 0 && human.pos == cell && human.is_frozen) {
                human.is_frozen = false;
                add_log(tr("[ICE] Explosion melted ice under Human! Unfrozen.",
                           "[BANG] Vu no lam tan bang duoi chan Nguoi! Giai bang."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
            }
            for (auto& z : zombies) {
                if (z->hp > 0 && z->pos == cell && z->is_frozen) {
                    z->is_frozen = false;
                    add_log(tr("[ICE] Explosion melted ice under " + z->name + "! Unfrozen.",
                               "[BANG] Vu no lam tan bang duoi chan " + z->name + "! Giai bang."), ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                }
            }
        }
    }
    if (!explosion_melted_ice.empty()) thaw_loot_and_grenades_at(explosion_melted_ice);
    if (ice_melted > 0) {
        add_log(tr("[ICE] Explosion melted " + std::to_string(ice_melted) + " ice cell(s) into water!",
                   "[BANG] Vu no lam tan chay " + std::to_string(ice_melted) + " o bang thanh nuoc!"),
                ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
    }

    // Đánh dấu zombie nổ nguồn đã phát nổ xong, cho phép spawn loot sau vụ nổ
    if (is_zombie_exploding) {
        for (auto& z : zombies) {
            if (z->hp <= 0 && z->type == ZombieType::Exploding && !z->has_exploded
                && z->pos.x == cx && z->pos.y == cy) {
                z->has_exploded = true;
                break;
            }
        }
    }

    check_victory_conditions(); 

    for (auto pos : chain_reactions) {
        queue_explosion(pos.x, pos.y, true);
    }
}

bool GameState::call_airstrike() {
    using namespace GameConstants::Weapons;
    if (!can_human_act() || human.stamina<AIRSTRIKE_COST || airstrike_boundary>=0 || current_turn-airstrike_turn<AIRSTRIKE_COOLDOWN) return false;
    human.stamina-=AIRSTRIKE_COST;
    airstrike_turn=current_turn; airstrike_boundary=std::uniform_int_distribution<int>(0,3)(rng); ++airstrike_calls;
    add_log("[RADIO] Signal received. Support is on its way.",ImVec4(.6f,.9f,1,1));
    return true;
}
bool GameState::resolve_airstrike(int boundary) {
    using namespace GameConstants::Weapons;
    if (airstrike_boundary!=boundary || current_turn!=airstrike_turn+(boundary==3?1:0)) return false;
    airstrike_boundary=-1;
    Position target{0,0};
    if (dark_cloud_active) {
        target={std::uniform_int_distribution<int>(0,width-1)(rng),std::uniform_int_distribution<int>(0,height-1)(rng)};
    } else {
        std::vector<Position> actors, ties;
        if(human.hp>0) actors.push_back(human.pos);
        for(auto& z:zombies) if(z->hp>0) actors.push_back(z->pos);
        int best=-1, imbalance=0;
        for(int x=0;x<width;++x) for(int y=0;y<height;++y) {
            int n=0,sx=0,sy=0;
            for(auto p:actors) if(std::abs(p.x-x)<=2 && std::abs(p.y-y)<=2) {++n;sx+=p.x-x;sy+=p.y-y;}
            int d=sx*sx+sy*sy;
            if(n>best || (n==best && d<imbalance)) {best=n;imbalance=d;ties.clear();}
            if(n==best && d==imbalance) ties.push_back({x,y});
        }
        target=ties[std::uniform_int_distribution<size_t>(0,ties.size()-1)(rng)];
    }
    airstrike_aim=target;
    if(ambient_weather==FXType::Wind) {
        target.x=std::clamp(target.x+AIRSTRIKE_DRIFT*ambient_wind_dx,0,width-1);
        target.y=std::clamp(target.y+AIRSTRIKE_DRIFT*ambient_wind_dy,0,height-1);
    }
    add_log("[RADIO] Air support has arrived!",ImVec4(.6f,.9f,1,1));
    airstrike_impact=target;
    airstrike_impact_pending=true;
    airstrike_flyover_remaining=GameConstants::Presentation::AIRSTRIKE_FLYOVER_SECONDS;
    sfx("airstrike_flyover");
    return true;
}
int GameState::achievement_score() const {
    int kills=0;for(auto& z:zombies) if(z->hp<=0) ++kills;
    return std::max(0,kills*100+(game_won?500+std::max(0,turn_limit-current_turn)*10:0)+std::max(0,human.hp)*20-airstrike_calls*GameConstants::Weapons::AIRSTRIKE_SCORE_PENALTY);
}
