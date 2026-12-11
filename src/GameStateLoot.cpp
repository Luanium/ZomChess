#include "GameStateModule.h"
#include "CleverTactics.h"

void GameState::destroy_loot_at_cells(const std::vector<Position>& cells) {
    int destroyed = 0;
    std::erase_if(baits,[&](Position p){return std::find(cells.begin(),cells.end(),p)!=cells.end();});
    loot_drops.erase(std::remove_if(loot_drops.begin(), loot_drops.end(),
        [&](const LootDrop& ld) {
            if(ld.frozen_under_ice) return false;
            for (const auto& p : cells) {
                if (ld.pos == p) { destroyed++; return true; }
            }
            return false;
        }), loot_drops.end());
    if (destroyed > 0) {
        add_log(tr("[LOOT] " + std::to_string(destroyed) + " loot drop(s) destroyed!",
                   "[LOOT] " + std::to_string(destroyed) + " goi do bi pha huy!"),
                ImVec4(0.6f, 0.4f, 0.1f, 1.0f));
    }
}

void GameState::check_loot_on_fire() {
    std::erase_if(baits,[&](Position p){return grid[p.x][p.y]==Terrain::Fire;});
    // Inspect only tiles occupied by loot, rather than scan the entire grid
    // and compare every drop against a temporary vector of fire positions.
    const auto before = loot_drops.size();
    std::erase_if(loot_drops, [&](const LootDrop& ld) {
        const auto [x, y] = ld.pos;
        return x >= 0 && x < width && y >= 0 && y < height && grid[x][y] == Terrain::Fire;
    });
    const auto destroyed = before - loot_drops.size();
    if (destroyed > 0) {
        add_log(tr("[LOOT] " + std::to_string(destroyed) + " loot drop(s) destroyed!",
                   "[LOOT] " + std::to_string(destroyed) + " goi do bi pha huy!"),
                ImVec4(0.6f, 0.4f, 0.1f, 1.0f));
    }
}

void GameState::thaw_loot_and_grenades_at(const std::vector<Position>& cells) {
    // Khi ô Ice tan thành Water, giải đóng băng loot và grenade bị kẹt tại đó
    for (auto& ld : loot_drops) {
        if (!ld.frozen_under_ice) continue;
        for (const auto& p : cells) {
            if (ld.pos == p) { ld.frozen_under_ice = false; break; }
        }
    }
    for (auto& g : active_grenades) {
        if (!g.active || !g.frozen_under_ice) continue;
        for (const auto& p : cells) {
            if (g.pos == p) { g.frozen_under_ice = false; break; }
        }
    }
}

void GameState::use_ice_pick() {
    if (human.hp <= 0) return;
    int px = human.pos.x, py = human.pos.y;
    if (grid[px][py] != Terrain::Ice) return;

    int cost = human.is_frozen
        ? GameConstants::Weapons::ICE_PICK_STAMINA_COST_FROZEN
        : GameConstants::Weapons::ICE_PICK_STAMINA_COST_NORMAL;

    if (human.stamina < cost) {
        add_log(tr("[ICE PICK] Not enough stamina! Need " + std::to_string(cost) + " stamina.",
                   "[CUOC PHA BANG] Khong du the luc! Can " + std::to_string(cost) + " the luc."),
                ImVec4(0.5f, 0.75f, 1.0f, 1.0f));
        return;
    }

    human.stamina -= cost;
    grid[px][py] = Terrain::Water;
    terrain_transitions.push_back({Position{px, py}, Terrain::Ice, Terrain::Water, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
    thaw_loot_and_grenades_at({{px, py}});
    reactivate_mines_at({{px, py}});
    sfx("ice_pick");

    if (human.is_frozen) {
        human.is_frozen = false;
        add_log(tr("[ICE PICK] Human breaks the ice and escapes! Ice -> Water. (-2 stamina)",
                   "[CUOC PHA BANG] Nguoi pha bang thoat ra! Bang -> Nuoc. (-2 the luc)"),
                ImVec4(0.5f, 0.9f, 1.0f, 1.0f));
    } else {
        add_log(tr("[ICE PICK] Human breaks the ice underfoot! Ice -> Water. (-1 stamina)",
                   "[CUOC PHA BANG] Nguoi pha bang duoi chan! Bang -> Nuoc. (-1 the luc)"),
                ImVec4(0.5f, 0.9f, 1.0f, 1.0f));
    }

    // Auto-pickup any loot now accessible
    check_loot_pickup();
    input_mode = InputMode::MoveMode;
}

void GameState::spawn_loot_for_newly_dead() {
    for (auto& z : zombies) {
        if (z->hp <= 0 && !z->loot_spawned) {
            // Exploding zombie: hoãn spawn loot cho đến khi nổ xong
            // để tránh cú nổ tự phá hủy loot của chính nó
            if (z->type == ZombieType::Exploding && !z->has_exploded) continue;
            z->loot_spawned = true;

            spawn_loot_at(z->pos);
        }
    }
}

void GameState::spawn_loot_at(Position pos) {
    // Xác suất loot: 40% junk, 60% item hữu ích
    std::uniform_int_distribution<int> roll(0, GameConstants::Loot::ROLL_SCALE-1);
    int r = roll(rng);

    LootType type;
    if (r < GameConstants::Loot::BAIT_ROLLS) {
        type = LootType::Bait;
    } else if (r < GameConstants::Loot::JUNK_END) {
        type = LootType::Junk; // 40%
    } else if (r < GameConstants::Loot::PISTOL_END) {
        type = LootType::PistolAmmo; // 12%
    } else if (r < GameConstants::Loot::STAMINA_END) {
        type = LootType::StaminaPotion; // 10%
    } else if (r < GameConstants::Loot::HEALTH_END) {
        type = LootType::HealthPotion; // 10%
    } else if (r < GameConstants::Loot::SHOTGUN_END) {
        type = LootType::ShotgunAmmo; // 8%
    } else if (r < GameConstants::Loot::GRENADE_END) {
        type = LootType::Grenade; // 6%
    } else if (r < GameConstants::Loot::MOLOTOV_END) {
        type = LootType::Molotov; // 4%
    } else if (r < GameConstants::Loot::MINE_END) {
        type = LootType::Mine; // 4%
    } else {
        type = LootType::WarpBolt; // 1%
    }

    // Nhiều zombie có thể chết trên cùng một ô — mỗi zombie để lại loot riêng
    loot_drops.push_back({pos, type, 0.0f});
}

void GameState::reveal_loot(int actor,Position tile,LootType type){
    using namespace GameConstants;
    int amount=0;
    switch(type){
        case LootType::HealthPotion:amount=Defaults::LOOT_HP_POTION_AMOUNT;break;
        case LootType::StaminaPotion:amount=actor==VisualFX::HumanActor?Defaults::LOOT_STAMINA_RESTORE:1;break;
        case LootType::PistolAmmo:amount=Defaults::LOOT_PISTOL_AMMO_AMOUNT;break;
        case LootType::ShotgunAmmo:amount=Defaults::LOOT_SHOTGUN_AMMO_AMOUNT;break;
        case LootType::Junk:break;
        default:amount=Loot::EQUIPMENT_AMOUNT;break;
    }
    // Stack pickups in a short queue rather than overwrite each other.
    float delay=0;
    for(const auto& cue:loot_pickup_fx)if(cue.actor==actor)
        delay=std::max(delay,cue.delay+Presentation::LOOT_REVEAL_STAGGER-cue.age);
    loot_pickup_fx.push_back({actor,tile,type,amount,0,delay});
}

void GameState::check_loot_pickup() {
    if (human.hp <= 0) return;

    // Ô nước và ô Ice thông thường đều nhặt được bình thường
    // Chỉ loot bị kẹt dưới băng (frozen_under_ice) mới cần xử lý đặc biệt

    for (auto it = loot_drops.begin(); it != loot_drops.end(); ) {
        if (it->pos != human.pos) { ++it; continue; }

        // Loot bị kẹt dưới băng: người chơi phải chủ động dùng Ice Pick
        if (it->frozen_under_ice) {
            add_log(tr("[LOOT] Loot is frozen under ice. Use Ice Pick to break through!",
                       "[LOOT] Do bi ket duoi bang. Dung Cuoc Pha Bang de lay!"),
                    ImVec4(0.5f, 0.75f, 1.0f, 1.0f));
            ++it; continue;
        }

        record_loot.pickup(it->type);
        reveal_loot(VisualFX::HumanActor,human.pos,it->type);
        switch (it->type) {
                case LootType::Bait:
                    ++human.bait; sfx("loot_pickup"); add_log("[LOOT] Bait +1", ImVec4(1,.7f,.2f,1)); break;
                case LootType::Junk:
                    sfx("loot_pickup"); // junk pickup
                    add_log(tr("[LOOT] You found... a zombie's old sock. Useless.",
                               "[LOOT] Ban nhat duoc... chiec tat cu cua zombie. Vo dung."),
                            ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
                    break;
                case LootType::HealthPotion:
                    human.hp += GameConstants::Defaults::LOOT_HP_POTION_AMOUNT;
                    floating_texts.push_back({human.pos, +GameConstants::Defaults::LOOT_HP_POTION_AMOUNT, 1.0f, 1.0f});
                    sfx("heal");
                    add_log(tr("[LOOT] Health Potion! +1 HP.", "[LOOT] Binh mau! +1 HP."),
                            ImVec4(0.2f, 1.0f, 0.4f, 1.0f));
                    break;
                case LootType::StaminaPotion:
                    human.stamina = GameConstants::Defaults::LOOT_STAMINA_RESTORE;
                    sfx("heal");
                    add_log(tr("[LOOT] Stamina Potion! Stamina restored to 6.", "[LOOT] Binh the luc! Stamina phuc hoi ve 6."),
                            ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
                    break;
                case LootType::PistolAmmo:
                    human.pistol_ammo += GameConstants::Defaults::LOOT_PISTOL_AMMO_AMOUNT;
                    sfx("loot_pickup");
                    add_log(tr("[LOOT] Pistol Ammo! +3 rounds.", "[LOOT] Dan luc! +3 vien."),
                            ImVec4(1.0f, 0.95f, 0.35f, 1.0f));
                    break;
                case LootType::ShotgunAmmo:
                    human.shotgun_ammo += GameConstants::Defaults::LOOT_SHOTGUN_AMMO_AMOUNT;
                    sfx("loot_pickup");
                    add_log(tr("[LOOT] Shotgun Shell! +1 shell.", "[LOOT] Dan shotgun! +1 vien."),
                            ImVec4(1.0f, 0.7f, 0.2f, 1.0f));
                    break;
                case LootType::Grenade:
                    human.grenades += GameConstants::Loot::EQUIPMENT_AMOUNT;
                    sfx("loot_pickup");
                    add_log(tr("[LOOT] Grenade! +1 grenade.", "[LOOT] Luu dan! +1 qua."),
                            ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
                    break;
                case LootType::Molotov:
                    human.molotovs += GameConstants::Loot::EQUIPMENT_AMOUNT;
                    sfx("loot_pickup");
                    add_log(tr("[LOOT] Molotov Cocktail! +1 molotov.", "[LOOT] Bom xang! +1 chai."),
                            ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
                    break;
                case LootType::Mine:
                    human.mines += GameConstants::Loot::EQUIPMENT_AMOUNT;
                    sfx("loot_pickup");
                    add_log(tr("[LOOT] Land Mine! +1 mine.", "[LOOT] Min! +1 qua."),
                            ImVec4(0.9f, 0.9f, 0.2f, 1.0f));
                    break;
                case LootType::WarpBolt:
                    human.warp_ammo += GameConstants::Loot::EQUIPMENT_AMOUNT;
                    sfx("loot_pickup");
                    add_log(tr("[LOOT] Warp Bolt! A rare rift charge. +1.", "[LOOT] Warp Bolt! Vien dan hiem. +1."),
                            ImVec4(0.6f, 0.3f, 1.0f, 1.0f));
                    break;
            }
            it = loot_drops.erase(it);
    }
}

// ── Clever Zombie loot pickup ─────────────────────────────────────────────
// Called after a Clever Zombie moves. Picks up any non-frozen loot on its tile.
// HP potion: increases HP. Stamina potion: grants an extra turn this round.
// Weapon ammo: stored on the zombie itself for use in future turns.
void GameState::clever_zombie_check_loot_pickup(size_t idx) {
    auto& zom = zombies[idx];
    if (zom->hp <= 0 || zom->type != ZombieType::Clever) return;

    for (auto it = loot_drops.begin(); it != loot_drops.end(); ) {
        if (it->pos != zom->pos) { ++it; continue; }

        // Cannot pick up loot frozen under ice
        if (it->frozen_under_ice) { ++it; continue; }

        reveal_loot(static_cast<int>(idx),zom->pos,it->type);
        switch (it->type) {
            case LootType::Junk:
                add_log("-> " + zom->name + " sniffs the loot... just junk.",
                        ImVec4(0.5f, 0.5f, 0.5f, 1.0f));
                break;
            case LootType::HealthPotion:
                zom->hp += GameConstants::Defaults::LOOT_HP_POTION_AMOUNT;
                zom->max_hp = std::max(zom->max_hp, zom->hp);
                floating_texts.push_back({zom->pos, +GameConstants::Defaults::LOOT_HP_POTION_AMOUNT, 1.0f, 1.0f});
                sfx("zombie_loot");
                add_log("-> " + zom->name + " gulps a Health Potion! +1 HP.",
                        ImVec4(0.2f, 1.0f, 0.4f, 1.0f));
                break;
            case LootType::StaminaPotion:
                sfx("zombie_loot");
                // Grant an extra full turn: the zombie gets another complete action cycle
                // (including move + attack opportunity) after its current turn ends.
                zom->extra_turn = true;
                add_log("-> " + zom->name + " drinks a Stamina Potion! Gains an extra full turn.",
                        ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
                break;
            case LootType::PistolAmmo:
                zom->pistol_ammo += GameConstants::Defaults::LOOT_PISTOL_AMMO_AMOUNT;
                sfx("zombie_loot");
                add_log("-> " + zom->name + " pockets pistol ammo! +3 rounds.",
                        ImVec4(1.0f, 0.95f, 0.35f, 1.0f));
                break;
            case LootType::ShotgunAmmo:
                zom->shotgun_ammo += GameConstants::Defaults::LOOT_SHOTGUN_AMMO_AMOUNT;
                sfx("zombie_loot");
                add_log("-> " + zom->name + " grabs a shotgun shell! +1 shell.",
                        ImVec4(1.0f, 0.7f, 0.2f, 1.0f));
                break;
            case LootType::Grenade:
                zom->grenades += GameConstants::Loot::EQUIPMENT_AMOUNT;
                sfx("zombie_loot");
                add_log("-> " + zom->name + " picks up a grenade! +1 grenade.",
                        ImVec4(0.3f, 1.0f, 0.3f, 1.0f));
                break;
            case LootType::Molotov:
                zom->molotovs += GameConstants::Loot::EQUIPMENT_AMOUNT;
                sfx("zombie_loot");
                add_log("-> " + zom->name + " snatches a Molotov! +1 molotov.",
                        ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
                break;
            case LootType::Mine:
                zom->mines += GameConstants::Loot::EQUIPMENT_AMOUNT;
                sfx("zombie_loot");
                add_log("-> " + zom->name + " finds a Mine! +1 mine.",
                        ImVec4(0.9f, 0.9f, 0.2f, 1.0f));
                break;
            case LootType::Bait: ++zom->bait; sfx("zombie_loot"); add_log("-> "+zom->name+" picks up bait.",ImVec4(.8f,.8f,.4f,1)); clever_throw_bait(idx); break;
            case LootType::WarpBolt:
                zom->warp_ammo += GameConstants::Loot::EQUIPMENT_AMOUNT;
                sfx("zombie_loot");
                add_log("-> " + zom->name + " finds a Warp Bolt! +1.",
                        ImVec4(0.6f, 0.3f, 1.0f, 1.0f));
                break;
        }
        it = loot_drops.erase(it);
    }
}

// A tactical policy chooses a useful weapon and direction without consuming
// gameplay RNG. The existing execution paths resolve actual random outcomes.
bool GameState::clever_throw_bait(size_t idx){
    auto& zom=zombies[idx];
    if(zom->bait>0){
        int dx=0,dy=0;
        do {dx=std::uniform_int_distribution<int>(-1,1)(rng);dy=std::uniform_int_distribution<int>(-1,1)(rng);}while(dx==0&&dy==0);
        const int steps=std::uniform_int_distribution<int>(GameConstants::Weapons::BAIT_MIN_STEPS,GameConstants::Weapons::BAIT_MAX_STEPS)(rng);
        Position landing=zom->pos;
        for(int k=1;k<=steps;++k){
            Position p{zom->pos.x+dx*k,zom->pos.y+dy*k};
            if(p.x<0||p.y<0||p.x>=width||p.y>=height)break;
            if(grid[p.x][p.y]!=Terrain::Wall)landing=p;
        }
        --zom->bait;
        bait_flights.push_back({zom->pos,landing});
        add_log("-> "+zom->name+" randomly throws bait.",ImVec4(.8f,.8f,.4f,1));
        return true;
    }
    return false;
}
bool GameState::clever_zombie_use_weapon(size_t idx) {
    if(idx>=zombies.size())return false;
    auto& zom=zombies[idx];
    if(clever_throw_bait(idx))return true;
    const auto action=ai::chooseCleverAction(*this,idx);
    const int vx=action.direction.x,vy=action.direction.y;
    using ai::CleverWeapon;
    switch(action.weapon) {
    case CleverWeapon::Pistol: { // Pistol
        zom->pistol_ammo--;
        sfx("pistol");
        add_log("-> " + zom->name + " raises a pistol!", ImVec4(1.0f, 0.85f, 0.3f, 1.0f));
        // Ray-cast in chosen direction
        Position hit_pos = zom->pos;
        bool hit_something = false;
        for (int step = 1; step <= GameConstants::Weapons::PISTOL_RANGE; ++step) {
            int cx = zom->pos.x + vx * step;
            int cy = zom->pos.y + vy * step;
            if (cx < 0 || cx >= width || cy < 0 || cy >= height) break;
            if (grid[cx][cy] == Terrain::Wall) { hit_pos = {cx, cy}; break; }
            // Mine blocks bullet (same as human pistol)
            if (mine_grid[cx][cy] && !mine_deactivated[cx][cy]) {
                hit_pos = {cx, cy};
                hit_something = true;
                break;
            }
            hit_pos = {cx, cy};
            // Hit human
            if (human.hp > 0 && human.pos == Position{cx, cy}) {
                hit_something = true;
                int dist = distance(zom->pos, hit_pos);
                double chance = std::exp(-((double)(dist - 1) / GameConstants::Weapons::PISTOL_ACCURACY_LAMBDA));
                std::uniform_real_distribution<double> dc(0.0, 1.0);
                if (dc(rng) <= chance) {
                    { const int oldHp=human.hp; human.hp = std::max(0, human.hp - GameConstants::Weapons::PISTOL_DAMAGE); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
                    floating_texts.push_back({human.pos, -GameConstants::Weapons::PISTOL_DAMAGE, 1.0f, 1.0f});
                    add_log("-> " + zom->name + " pistol round hits Human! -" +
                            std::to_string(GameConstants::Weapons::PISTOL_DAMAGE) + " HP.",
                            ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
                } else {
                    add_log("-> " + zom->name + " pistol round misses Human!",
                            ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
                }
                break;
            }
            // Hit another zombie (friendly fire)
            bool hit_z = false;
            for (size_t k = 0; k < zombies.size(); ++k) {
                if (k == idx) continue;
                if (zombies[k]->hp > 0 && zombies[k]->pos == Position{cx, cy}) {
                    hit_something = true;
                    int dist = distance(zom->pos, hit_pos);
                    double chance = std::exp(-((double)(dist - 1) / GameConstants::Weapons::PISTOL_ACCURACY_LAMBDA));
                    std::uniform_real_distribution<double> dc(0.0, 1.0);
                    if (dc(rng) <= chance) {
                        { const int oldHp=zombies[k]->hp; zombies[k]->hp -= GameConstants::Weapons::PISTOL_DAMAGE; if(oldHp>0 && zombies[k]->hp<oldHp) sfx(zombies[k]->hp<=0?"zombie_death":"zombie_hurt"); }
                        floating_texts.push_back({zombies[k]->pos, -GameConstants::Weapons::PISTOL_DAMAGE, 1.0f, 1.0f});
                        add_log("-> " + zom->name + " pistol round hits Zombie #" +
                                std::to_string(k + 1) + "! -1 HP.",
                                ImVec4(1.0f, 0.6f, 0.3f, 1.0f));
                        if (zombies[k]->hp <= 0 && zombies[k]->type == ZombieType::Exploding)
                            queue_explosion(zombies[k]->pos.x, zombies[k]->pos.y, true);
                    } else {
                        add_log("-> " + zom->name + " pistol round misses Zombie #" +
                                std::to_string(k + 1) + ".",
                                ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
                    }
                    hit_z = true; break;
                }
            }
            if (hit_z) break;
        }
        active_fx.type = FXType::Pistol;
        active_fx.visual_actor = static_cast<int>(idx);
        active_fx.visual_target = VisualFX::NoActor;
        active_fx.visual_damage = 0;
        active_fx.visual_origin = zom->pos;
        active_fx.visual_direction = Position{vx,vy};
        active_fx.visual_grenade = static_cast<size_t>(-1);
        active_fx.timer = GameConstants::Timing::FX_PISTOL_DURATION;
        active_fx.max_duration = GameConstants::Timing::FX_PISTOL_DURATION;
        active_fx.start_p = getCellCenter(zom->pos.x, zom->pos.y, GameConstants::Presentation::CELL_SIZE, GameConstants::Presentation::BOARD_OFFSET);
        active_fx.end_p   = getCellCenter(hit_pos.x,  hit_pos.y,  GameConstants::Presentation::CELL_SIZE, GameConstants::Presentation::BOARD_OFFSET);
        // Detonate mine if bullet stopped on one
        if (mine_grid[hit_pos.x][hit_pos.y] && !mine_deactivated[hit_pos.x][hit_pos.y]) {
            mine_grid[hit_pos.x][hit_pos.y] = false;
            add_log("-> " + zom->name + " pistol round hit a mine! Detonation!", ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
            queue_explosion(hit_pos.x, hit_pos.y);
        }
        if (!hit_something) add_log("-> " + zom->name + " pistol shot hits no target.", ImVec4(0.7f, 0.7f, 0.7f, 1.0f));
        check_victory_conditions();
        return true;
    }

    case CleverWeapon::Shotgun: { // Shotgun
        zom->shotgun_ammo--;
        sfx("shotgun");
        add_log("-> " + zom->name + " fires a shotgun blast!", ImVec4(1.0f, 0.75f, 0.3f, 1.0f));
        active_fx.type = FXType::Shotgun;
        active_fx.visual_actor = static_cast<int>(idx);
        active_fx.visual_target = VisualFX::NoActor;
        active_fx.visual_damage = 0;
        active_fx.visual_origin = zom->pos;
        active_fx.visual_direction = Position{vx,vy};
        active_fx.visual_grenade = static_cast<size_t>(-1);
        active_fx.timer = GameConstants::Timing::FX_SHOTGUN_DURATION;
        active_fx.max_duration = GameConstants::Timing::FX_SHOTGUN_DURATION;
        active_fx.blast_cells.clear();
        active_fx.start_p = getCellCenter(zom->pos.x, zom->pos.y, GameConstants::Presentation::CELL_SIZE, GameConstants::Presentation::BOARD_OFFSET);

        int sg_first_x = zom->pos.x + vx;
        int sg_first_y = zom->pos.y + vy;

        // First cell wall: recoil (zombie is knocked back, wall destroyed), blast cancelled
        bool is_first_cell_wall = false;
        if (sg_first_x >= 0 && sg_first_x < width && sg_first_y >= 0 && sg_first_y < height) {
            if (grid[sg_first_x][sg_first_y] == Terrain::Wall) is_first_cell_wall = true;
        }
        if (is_first_cell_wall) {
            grid[sg_first_x][sg_first_y] = Terrain::Dirt;
            int rx = zom->pos.x - vx, ry = zom->pos.y - vy;
            bool can_recoil = (rx >= 0 && rx < width && ry >= 0 && ry < height &&
                               grid[rx][ry] != Terrain::Wall);
            if (can_recoil) {
                bool blocked_by_entity = (human.hp > 0 && human.pos == Position{rx, ry});
                if (!blocked_by_entity) {
                    for (const auto& z2 : zombies)
                        if (z2->hp > 0 && z2->pos == Position{rx, ry}) { blocked_by_entity = true; break; }
                }
                if (!blocked_by_entity) {
                    zom->pos = {rx, ry};
                    add_log("-> " + zom->name + " shotgun recoil pushes it back 1 tile.", ImVec4(1.0f, 0.5f, 0.0f, 1.0f));
                } else {
                    { const int oldHp=zom->hp; zom->hp = std::max(0, zom->hp - GameConstants::Logic::SHOTGUN_RECOIL_DAMAGE); if(oldHp>0 && zom->hp<oldHp) sfx(zom->hp<=0?"zombie_death":"zombie_hurt"); }
                    floating_texts.push_back({zom->pos, -GameConstants::Logic::SHOTGUN_RECOIL_DAMAGE, 1.0f, 1.0f});
                    add_log("-> " + zom->name + " recoil blocked! -1 HP and wall destroyed.", ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
                }
            } else {
                { const int oldHp=zom->hp; zom->hp = std::max(0, zom->hp - GameConstants::Logic::SHOTGUN_RECOIL_DAMAGE); if(oldHp>0 && zom->hp<oldHp) sfx(zom->hp<=0?"zombie_death":"zombie_hurt"); }
                floating_texts.push_back({zom->pos, -GameConstants::Logic::SHOTGUN_RECOIL_DAMAGE, 1.0f, 1.0f});
                add_log("-> " + zom->name + " recoil blocked! -1 HP and wall destroyed.", ImVec4(1.0f, 0.2f, 0.2f, 1.0f));
            }
            check_victory_conditions();
            return true;
        }

        active_fx.blast_cells=ai::shotgunCells(*this,zom->pos,{vx,vy});

        destroy_loot_at_cells(active_fx.blast_cells);
        // Destroy any Wall tile in blast_cells (only the direct-front wall qualifies)
        for (const auto& cell : active_fx.blast_cells) {
            if (grid[cell.x][cell.y] == Terrain::Wall) {
                grid[cell.x][cell.y] = Terrain::Dirt;
                add_log("-> " + zom->name + " shotgun blast destroyed wall at (" +
                        std::to_string(cell.x + 1) + ", " + std::to_string(cell.y + 1) + ")!",
                        ImVec4(1.0f, 0.7f, 0.3f, 1.0f));
            }
        }
        // Explode mines in blast
        for (const auto& cell : active_fx.blast_cells) {
            if (mine_grid[cell.x][cell.y] && !mine_deactivated[cell.x][cell.y]) {
                mine_grid[cell.x][cell.y] = false;
                queue_explosion(cell.x, cell.y);
            }
        }

        // Hit human
        for (const auto& cell : active_fx.blast_cells) {
            if (human.hp > 0 && human.pos == cell) {
                { const int oldHp=human.hp; human.hp = std::max(0, human.hp - GameConstants::Weapons::SHOTGUN_DAMAGE); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
                floating_texts.push_back({human.pos, -GameConstants::Weapons::SHOTGUN_DAMAGE, 1.0f, 1.0f});
                add_log("-> " + zom->name + " blasts Human with shotgun! -1 HP.",
                        ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
                // Knockback human in blast direction
                int rx = human.pos.x + vx, ry = human.pos.y + vy;
                if (rx >= 0 && rx < width && ry >= 0 && ry < height && grid[rx][ry] != Terrain::Wall) {
                    bool blocked = false;
                    for (const auto& z2 : zombies)
                        if (z2->hp > 0 && z2->pos == Position{rx, ry}) { blocked = true; break; }
                    if (!blocked) human.pos = {rx, ry};
                    else {
                        // Collision damage
                        { const int oldHp=human.hp; human.hp = std::max(0, human.hp - GameConstants::Logic::HUMAN_ZOMBIE_COLLISION_DAMAGE); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
                        floating_texts.push_back({human.pos, -GameConstants::Logic::HUMAN_ZOMBIE_COLLISION_DAMAGE, 1.0f, 1.0f});
                        add_log("-> Human collision! -" + std::to_string(GameConstants::Logic::HUMAN_ZOMBIE_COLLISION_DAMAGE) + " HP.", ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
                    }
                } else if (rx >= 0 && rx < width && ry >= 0 && ry < height) {
                    // Wall behind human
                    { const int oldHp=human.hp; human.hp = std::max(0, human.hp - GameConstants::Logic::HUMAN_RECOIL_BLOCKED_DAMAGE); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
                    floating_texts.push_back({human.pos, -GameConstants::Logic::HUMAN_RECOIL_BLOCKED_DAMAGE, 1.0f, 1.0f});
                    add_log("-> Human knocked into wall! -" + std::to_string(GameConstants::Logic::HUMAN_RECOIL_BLOCKED_DAMAGE) + " HP.", ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
                }
                check_fire_interactions();
                check_mine_interactions();
                break;
            }
        }
        // Hit other zombies in blast — with knockback
        for (size_t k = 0; k < zombies.size(); ++k) {
            if (k == idx || zombies[k]->hp <= 0) continue;
            for (const auto& cell : active_fx.blast_cells) {
                if (zombies[k]->pos == cell) {
                    { const int oldHp=zombies[k]->hp; zombies[k]->hp -= GameConstants::Weapons::SHOTGUN_DAMAGE; if(oldHp>0 && zombies[k]->hp<oldHp) sfx(zombies[k]->hp<=0?"zombie_death":"zombie_hurt"); }
                    floating_texts.push_back({zombies[k]->pos, -GameConstants::Weapons::SHOTGUN_DAMAGE, 1.0f, 1.0f});
                    add_log("-> " + zom->name + " shotgun blast hits Zombie #" +
                            std::to_string(k + 1) + "! -1 HP.",
                            ImVec4(1.0f, 0.6f, 0.3f, 1.0f));
                    if (zombies[k]->is_frozen) {
                        zombies[k]->is_frozen = false;
                        add_log("-> Shotgun blast shattered ice! Zombie #" + std::to_string(k + 1) + " unfrozen.", ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                    }
                    if (zombies[k]->hp <= 0 && zombies[k]->type == ZombieType::Exploding) {
                        queue_explosion(zombies[k]->pos.x, zombies[k]->pos.y, true);
                        break;
                    }
                    // Knockback the hit zombie
                    int rx = zombies[k]->pos.x + vx, ry = zombies[k]->pos.y + vy;
                    if (rx >= 0 && rx < width && ry >= 0 && ry < height && grid[rx][ry] != Terrain::Wall) {
                        bool blocked_kb = false;
                        if (human.hp > 0 && human.pos == Position{rx, ry}) blocked_kb = true;
                        if (!blocked_kb) {
                            for (size_t j = 0; j < zombies.size(); ++j) {
                                if (j != k && zombies[j]->hp > 0 && zombies[j]->pos == Position{rx, ry}) { blocked_kb = true; break; }
                            }
                        }
                        if (!blocked_kb) {
                            zombies[k]->pos = {rx, ry};
                            if (grid[rx][ry] == Terrain::Fire && !zombies[k]->is_burning)
                                zombies[k]->is_burning = true;
                        } else {
                            { const int oldHp=zombies[k]->hp; zombies[k]->hp -= GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE; if(oldHp>0 && zombies[k]->hp<oldHp) sfx(zombies[k]->hp<=0?"zombie_death":"zombie_hurt"); }
                            floating_texts.push_back({zombies[k]->pos, -GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE, 1.0f, 1.0f});
                            add_log("-> Zombie #" + std::to_string(k + 1) + " collision! -1 HP.", ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
                            if (zombies[k]->hp <= 0 && zombies[k]->type == ZombieType::Exploding)
                                queue_explosion(zombies[k]->pos.x, zombies[k]->pos.y, true);
                        }
                    } else if (rx >= 0 && rx < width && ry >= 0 && ry < height) {
                        { const int oldHp=zombies[k]->hp; zombies[k]->hp -= GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE; if(oldHp>0 && zombies[k]->hp<oldHp) sfx(zombies[k]->hp<=0?"zombie_death":"zombie_hurt"); }
                        floating_texts.push_back({zombies[k]->pos, -GameConstants::Weapons::SHOTGUN_KNOCKBACK_DAMAGE, 1.0f, 1.0f});
                        add_log("-> Zombie #" + std::to_string(k + 1) + " knocked into wall! -1 HP.", ImVec4(1.0f, 0.4f, 0.4f, 1.0f));
                        if (zombies[k]->hp <= 0 && zombies[k]->type == ZombieType::Exploding)
                            queue_explosion(zombies[k]->pos.x, zombies[k]->pos.y, true);
                    }
                    break;
                }
            }
        }
        check_fire_interactions();
        check_victory_conditions();
        return true;
    }

    case CleverWeapon::Grenade: { // Grenade
        zom->grenades--;
        sfx("grenade_land");
        add_log("-> " + zom->name + " pulls the pin on a grenade!", ImVec4(0.5f, 1.0f, 0.5f, 1.0f));
        std::uniform_int_distribution<int> dist_steps(GameConstants::Weapons::GRENADE_MIN_STEPS, GameConstants::Weapons::GRENADE_MAX_STEPS);
        int total_steps = dist_steps(rng);
        Position landing_pos = zom->pos;
        bool all_walls = true;
        for (int step = 1; step <= total_steps; ++step) {
            int nx = zom->pos.x + vx * step;
            int ny = zom->pos.y + vy * step;
            if (nx < 0 || nx >= width || ny < 0 || ny >= height) break;
            if (grid[nx][ny] != Terrain::Wall) { landing_pos = {nx, ny}; all_walls = false; }
        }
        if (all_walls) {
            add_log("-> " + zom->name + " grenade blocked by walls — lands at its feet!",
                    ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
            queue_explosion(zom->pos.x, zom->pos.y);
        } else {
            GrenadeTimer g;
            g.active = true;
            g.pos = landing_pos;
            g.turns_left = GameConstants::Weapons::GRENADE_FUSE_TURNS;
            g.thrown_by_human = false;
            g.owner_zombie_idx = idx;
            active_grenades.push_back(g);
            active_fx.type = FXType::GrenadeFly;
            active_fx.visual_actor = static_cast<int>(idx);
            active_fx.visual_target = VisualFX::NoActor;
            active_fx.visual_damage = 0;
            active_fx.visual_origin = zom->pos;
            active_fx.visual_direction = Position{vx,vy};
            active_fx.visual_grenade = active_grenades.size()-1;
            active_fx.timer = GameConstants::Timing::FX_GRENADE_FLY_DURATION;
            active_fx.max_duration = GameConstants::Timing::FX_GRENADE_FLY_DURATION;
            active_fx.start_p = getCellCenter(zom->pos.x,    zom->pos.y,    GameConstants::Presentation::CELL_SIZE, GameConstants::Presentation::BOARD_OFFSET);
            active_fx.end_p   = getCellCenter(landing_pos.x, landing_pos.y, GameConstants::Presentation::CELL_SIZE, GameConstants::Presentation::BOARD_OFFSET);
            add_log("-> " + zom->name + " throws grenade to (" +
                    std::to_string(landing_pos.x + 1) + ", " + std::to_string(landing_pos.y + 1) + "), fuse is live!",
                    ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
        }
        return true;
    }

    case CleverWeapon::Molotov: { // Molotov
        zom->molotovs--;
        sfx("molotov");
        add_log("-> " + zom->name + " hurls a molotov cocktail!", ImVec4(1.0f, 0.55f, 0.1f, 1.0f));
        std::uniform_int_distribution<int> dist_steps(GameConstants::Weapons::MOLOTOV_MIN_STEPS, GameConstants::Weapons::MOLOTOV_MAX_STEPS);
        int max_steps = dist_steps(rng);
        Position landing_pos = zom->pos;
        bool all_walls = true;
        // no_fire_spread: set true only when hitting a frozen entity (unfreeze-only, same as human)
        bool no_fire_spread = false;
        for (int step = 1; step <= max_steps; ++step) {
            int cx = zom->pos.x + vx * step;
            int cy = zom->pos.y + vy * step;
            if (cx < 0 || cx >= width || cy < 0 || cy >= height) break;
            if (grid[cx][cy] != Terrain::Wall) { landing_pos = {cx, cy}; all_walls = false; }
            // Stop on human
            if (human.hp > 0 && human.pos == Position{cx, cy}) {
                landing_pos = {cx, cy}; all_walls = false;
                if (human.is_frozen) {
                    human.is_frozen = false;
                    no_fire_spread = true;
                    add_log("-> " + zom->name + " molotov unfreezes Human! No fire spread.",
                            ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
                } else {
                    { const int oldHp=human.hp; human.hp = std::max(0, human.hp - GameConstants::Weapons::MOLOTOV_IMPACT_DAMAGE); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
                    floating_texts.push_back({human.pos, -GameConstants::Weapons::MOLOTOV_IMPACT_DAMAGE, 1.0f, 1.0f});
                    add_log("-> " + zom->name + " molotov hits Human directly! -1 HP.",
                            ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
                    // is_burning is intentionally NOT set here; check_fire_interactions() handles ignition
                }
                break;
            }
            // Stop on zombie (friendly fire)
            bool stopped = false;
            for (size_t k = 0; k < zombies.size(); ++k) {
                if (k == idx || zombies[k]->hp <= 0) continue;
                if (zombies[k]->pos == Position{cx, cy}) {
                    landing_pos = {cx, cy}; all_walls = false;
                    if (zombies[k]->is_frozen) {
                        zombies[k]->is_frozen = false;
                        no_fire_spread = true;
                        add_log("-> " + zom->name + " molotov thaws Zombie #" +
                                std::to_string(k + 1) + "! No fire spread.",
                                ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
                    } else {
                        { const int oldHp=zombies[k]->hp; zombies[k]->hp -= GameConstants::Weapons::MOLOTOV_IMPACT_DAMAGE; if(oldHp>0 && zombies[k]->hp<oldHp) sfx(zombies[k]->hp<=0?"zombie_death":"zombie_hurt"); }
                        floating_texts.push_back({zombies[k]->pos, -GameConstants::Weapons::MOLOTOV_IMPACT_DAMAGE, 1.0f, 1.0f});
                        add_log("-> " + zom->name + " molotov hits Zombie #" +
                                std::to_string(k + 1) + "! -1 HP.",
                                ImVec4(1.0f, 0.6f, 0.3f, 1.0f));
                        if (zombies[k]->hp <= 0 && zombies[k]->type == ZombieType::Exploding)
                            queue_explosion(zombies[k]->pos.x, zombies[k]->pos.y, true);
                        // is_burning intentionally NOT set; check_fire_interactions() handles ignition
                    }
                    stopped = true; break;
                }
            }
            if (stopped) break;
        }
        active_fx.type = FXType::Molotov;
        active_fx.visual_actor = static_cast<int>(idx);
        active_fx.visual_target = VisualFX::NoActor;
        active_fx.visual_damage = 0;
        active_fx.visual_origin = zom->pos;
        active_fx.visual_direction = Position{vx,vy};
        active_fx.visual_grenade = static_cast<size_t>(-1);
        active_fx.timer = GameConstants::Timing::FX_MOLOTOV_DURATION;
        active_fx.max_duration = GameConstants::Timing::FX_MOLOTOV_DURATION;
        active_fx.start_p = getCellCenter(zom->pos.x,    zom->pos.y,    GameConstants::Presentation::CELL_SIZE, GameConstants::Presentation::BOARD_OFFSET);
        active_fx.end_p   = getCellCenter(landing_pos.x, landing_pos.y, GameConstants::Presentation::CELL_SIZE, GameConstants::Presentation::BOARD_OFFSET);

        if (!all_walls && !no_fire_spread) {
            // Apply terrain fire effects — identical to human molotov
            if (grid[landing_pos.x][landing_pos.y] == Terrain::Water) {
                add_log("-> " + zom->name + " molotov lands in water. Fizzled!", ImVec4(0.4f, 0.6f, 1.0f, 1.0f));
            } else if (grid[landing_pos.x][landing_pos.y] == Terrain::Ice) {
                grid[landing_pos.x][landing_pos.y] = Terrain::Water;
                terrain_transitions.push_back({landing_pos, Terrain::Ice, Terrain::Water, 0.0f, GameConstants::Ice::TERRAIN_TRANSITION_DURATION});
                thaw_loot_and_grenades_at({landing_pos});
                reactivate_mines_at({landing_pos});
                melt_adjacent_ice(landing_pos.x, landing_pos.y);
                // Unfreeze any entity standing on the now-melted cell
                if (human.hp > 0 && human.pos == landing_pos && human.is_frozen) {
                    human.is_frozen = false;
                    add_log("-> Molotov melted ice under Human! Unfrozen.", ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                }
                for (auto& z : zombies) {
                    if (z->hp > 0 && z->pos == landing_pos && z->is_frozen) {
                        z->is_frozen = false;
                        add_log("-> Molotov melted ice under " + z->name + "! Unfrozen.", ImVec4(0.7f, 0.9f, 1.0f, 1.0f));
                    }
                }
                add_log("-> " + zom->name + " molotov melts ice at (" +
                        std::to_string(landing_pos.x + 1) + ", " + std::to_string(landing_pos.y + 1) + ")!",
                        ImVec4(0.4f, 0.8f, 1.0f, 1.0f));
            } else if (grid[landing_pos.x][landing_pos.y] == Terrain::Fire) {
                // Reset burn duration on existing fire tile
                for (auto& fc : fire_cells) {
                    if (fc.pos.x == landing_pos.x && fc.pos.y == landing_pos.y) {
                        fc.duration = GameConstants::Weapons::MOLOTOV_FIRE_DURATION; break;
                    }
                }
                melt_adjacent_ice(landing_pos.x, landing_pos.y);
                add_log("-> " + zom->name + " molotov reignites fire at (" +
                        std::to_string(landing_pos.x + 1) + ", " + std::to_string(landing_pos.y + 1) + ")!",
                        ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
            } else if (grid[landing_pos.x][landing_pos.y] == Terrain::Dirt ||
                       grid[landing_pos.x][landing_pos.y] == Terrain::Forest) {
                set_cell_on_fire(landing_pos.x, landing_pos.y, GameConstants::Weapons::MOLOTOV_FIRE_DURATION);
                melt_adjacent_ice(landing_pos.x, landing_pos.y);
                add_log("-> " + zom->name + " molotov starts fire at (" +
                        std::to_string(landing_pos.x + 1) + ", " + std::to_string(landing_pos.y + 1) + ")!",
                        ImVec4(1.0f, 0.45f, 0.1f, 1.0f));
            }
        }
        check_fire_interactions();
        check_victory_conditions();
        return true;
    }

    case CleverWeapon::Mine: {
        const Position plant_pos=action.mineTile;
        zom->mines--;
        mine_grid[plant_pos.x][plant_pos.y] = true;
        zom->planted_mines.push_back(plant_pos);
        bool on_ice  = (grid[plant_pos.x][plant_pos.y] == Terrain::Ice);
        bool on_fire = (grid[plant_pos.x][plant_pos.y] == Terrain::Fire);
        if (on_ice) mine_deactivated[plant_pos.x][plant_pos.y] = true;
        add_log("-> " + zom->name + " plants a mine at (" +
                std::to_string(plant_pos.x + 1) + ", " + std::to_string(plant_pos.y + 1) + ")!" +
                (on_ice ? " (deactivated by ice)" : ""),
                ImVec4(0.9f, 0.9f, 0.2f, 1.0f));
        sfx("mine_plant");
        if (on_fire) {
            // Thermal trigger: mine explodes immediately on fire tile
            mine_grid[plant_pos.x][plant_pos.y] = false;
            add_log("[RADIO] Mine planted on fire — thermal trigger! Detonation!", ImVec4(1.0f, 0.4f, 0.0f, 1.0f));
            queue_explosion(plant_pos.x, plant_pos.y);
        }
        return true;
    }

    case CleverWeapon::Warp:
        execute_warp_bolt(static_cast<int>(idx),vx,vy);
        return true;
    default:
        return false;
    }
}
