#include "GameStateModule.h"

void GameState::end_turn_with_banner() {
    start_zombie_phase();
    turn_banner_fx.type = FXType::Electricity;
    turn_banner_fx.timer = GameConstants::Timing::FX_TURN_END_DURATION;
    turn_banner_fx.max_duration = GameConstants::Timing::FX_TURN_END_DURATION;
    turn_banner_fx.banner_text = "TURN ENDED";
}

void GameState::advance_frame(float dtSeconds, bool paused) {
    if (current_scene == GameScene::Playing) {
        for(auto& f:bait_flights){
            f.age+=dtSeconds;
            if(f.age>=BAIT_FLIGHT_TIME && grid[f.to.x][f.to.y]!=Terrain::Fire &&
                std::none_of(zombies.begin(),zombies.end(),[&](const auto& z){return z->hp>0&&z->pos==f.to;}))
                baits.push_back(f.to);
        }
        std::erase_if(bait_flights,[](const auto& f){return f.age>=BAIT_FLIGHT_TIME;});
        if (airstrike_flyover_remaining>0.f) {
            using namespace GameConstants::Presentation;
            airstrike_flyover_remaining=std::max(0.f,airstrike_flyover_remaining-dtSeconds);
            if(airstrike_impact_pending && airstrike_flyover_remaining<=AIRSTRIKE_FLYOVER_SECONDS*(1.f-AIRSTRIKE_IMPACT_FRACTION)){
                airstrike_impact_pending=false;
                queue_explosion(airstrike_impact.x,airstrike_impact.y);
            }
        }
        if (turn_banner_fx.type != FXType::None) {
            turn_banner_fx.timer -= dtSeconds;
            if (turn_banner_fx.timer <= 0.0f) {
                turn_banner_fx.type = FXType::None;
                turn_banner_fx.banner_text = "";
            }
        }
        if (active_fx.type != FXType::None) {
            active_fx.timer -= dtSeconds;
            if (active_fx.timer <= 0.0f) {
                FXType expired = active_fx.type;
                active_fx.type = FXType::None;

                // Apply deferred warp rift damage once the animation finishes
                if (expired == FXType::WarpBolt && !pending_warp_damage_positions.empty()) {
                    for (const auto& p : pending_warp_damage_positions) {
                        if (human.hp > 0 && human.pos == p) {
                            { const int oldHp=human.hp; human.hp = std::max(0, human.hp - GameConstants::Weapons::WARP_RIFT_DAMAGE); if(oldHp>human.hp)record_damage+=oldHp-human.hp; if(oldHp>0 && human.hp<oldHp) sfx(human.hp<=0?"human_death":"human_pain"); }
                            floating_texts.push_back({p, -GameConstants::Weapons::WARP_RIFT_DAMAGE, 1.0f, 1.0f});
                            add_log(tr("[WARP] Human is shaken by the rift! -1 HP.",
                                                   "[WARP] Nguoi bi chan dong boi ho khong gian! -1 HP."),
                                          ImVec4(0.7f, 0.4f, 1.0f, 1.0f));
                        }
                        for (size_t i = 0; i < zombies.size(); ++i) {
                            auto& z = zombies[i];
                            if (z->hp <= 0 || z->pos != p) continue;
                            { const int oldHp=z->hp; z->hp -= GameConstants::Weapons::WARP_RIFT_DAMAGE; if(oldHp>0 && z->hp<oldHp) sfx(z->hp<=0?"zombie_death":"zombie_hurt"); }
                            floating_texts.push_back({p, -GameConstants::Weapons::WARP_RIFT_DAMAGE, 1.0f, 1.0f});
                            add_log(tr("[WARP] " + z->name + " is shaken by the rift! -1 HP.",
                                                   "[WARP] " + z->name + " bi chan dong boi ho khong gian! -1 HP."),
                                          ImVec4(0.7f, 0.4f, 1.0f, 1.0f));
                            if (z->hp <= 0 && z->type == ZombieType::Exploding)
                                queue_explosion(z->pos.x, z->pos.y, true);
                        }
                    }
                    pending_warp_damage_positions.clear();
                    check_fire_interactions();
                    check_mine_interactions();
                    check_victory_conditions();
                }
            }
        }
        if (active_fx.type == FXType::None && !explosion_queue.empty()) {
            auto ev = explosion_queue.front();
            explosion_queue.pop();
            execute_explosion_internal(ev.cx, ev.cy, ev.is_zombie_exploding);
        }
        std::erase_if(attack_animations, [dtSeconds](auto& anim) {
            anim.timer -= dtSeconds;
            return anim.timer <= 0.0f;
        });
        std::erase_if(floating_texts, [dtSeconds](auto& anim) {
            anim.timer -= dtSeconds;
            return anim.timer <= 0.0f;
        });
        std::erase_if(loot_pickup_fx,[dtSeconds](auto& cue){
            cue.age+=dtSeconds;
            return cue.age>=cue.delay+GameConstants::Presentation::LOOT_REVEAL_DURATION;
        });
        for (auto& ld : loot_drops) ld.blink_timer += dtSeconds;

        std::erase_if(wind_push_animations, [dtSeconds](auto& anim) {
            anim.timer += dtSeconds;
            return anim.timer >= anim.duration;
        });

        if (multikill_banner_timer > 0.0f) {
            multikill_banner_timer -= dtSeconds;
            if (multikill_banner_timer <= 0.0f) {
                multikill_banner_timer = 0.0f;
                multikill_banner.clear();
                pending_multikill_count = 0;
            }
        }
        if (!pending_multikill_banner.empty() &&
            active_fx.type == FXType::None &&
            attack_animations.empty() &&
            explosion_queue.empty()) {
            multikill_banner       = pending_multikill_banner;
            multikill_banner_timer = GameState::MULTIKILL_BANNER_DURATION;
            pending_multikill_banner.clear();
        }

        if (phase == TurnPhase::HumanTurn && !game_over && !game_won &&
            human.is_paralyzed) {
            add_log(tr("[SHOCK] Human is paralyzed and cannot act! Turn ends automatically.",
                                   "[SOC] Human bi te liet va khong the hanh dong! Tu dong ket thuc luot."),
                          ImVec4(0.45f, 0.9f, 1.0f, 1.0f));
            end_turn_with_banner();
        }

        if (!paused && bait_flights.empty() && airstrike_flyover_remaining<=0.f) {
            update_zombie_logic(dtSeconds);
            update_environment_logic(dtSeconds);
        }
    }
}
