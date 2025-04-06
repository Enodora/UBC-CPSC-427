#include "animation_system.hpp"
#include "ai_system.hpp"
#include "world_init.hpp"
#include <iostream>

float ANIMATION_FRAME_TIME = 200.0f; // ms per frame

void AnimationSystem::step(float elapsed_ms)
{
    Entity playerEntity = registry.players.entities[0];
    Player& player = registry.players.get(playerEntity);
    Motion& playerMotion = registry.motions.get(playerEntity);

    // if player has animation
    if (registry.animations.has(playerEntity)) {
        Animation& anim = registry.animations.get(playerEntity);
        Motion& motion = registry.motions.get(playerEntity);

        anim.acc += elapsed_ms;
        // if time to change frame
        if (anim.acc >= ANIMATION_FRAME_TIME) {
            anim.acc -= ANIMATION_FRAME_TIME;
            anim.frame = (anim.frame + 1) % 3; // Cycle: 0, 1, 2

            RenderRequest& rr = registry.renderRequests.get(playerEntity);

            // Shoot animation
            if ((player.gender == 0 && anim.type == TEXTURE_ASSET_ID::MALE_SHOOT) ||
                (player.gender == 1 && anim.type == TEXTURE_ASSET_ID::PLAYER_SHOOT)) {
                
                // Set texture based on gender
                rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_SHOOT : TEXTURE_ASSET_ID::PLAYER_SHOOT;
                
                if (anim.frame == 2) {
                    // Reset to run animation based on gender
                    anim.type = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_RUN_1 : TEXTURE_ASSET_ID::PLAYER_RUN_1;
                    anim.acc = 0.0f;
                }
            }

            // Idle animation
            if (motion.velocity[0] < 20 && motion.velocity[0] > -20) {
                if ((player.gender == 0 && anim.type == TEXTURE_ASSET_ID::MALE_RUN_1) ||
                    (player.gender == 1 && anim.type == TEXTURE_ASSET_ID::PLAYER_RUN_1)) {
                    
                    if (anim.frame == 0)
                        rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_IDLE_1 : TEXTURE_ASSET_ID::PLAYER_IDLE_1;
                    else if (anim.frame == 1)
                        rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_IDLE_2 : TEXTURE_ASSET_ID::PLAYER_IDLE_2;
                    else if (anim.frame == 2)
                        rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_IDLE_3 : TEXTURE_ASSET_ID::PLAYER_IDLE_3;
                }
            }

            // Run animation
            if (motion.velocity[0] > 20 || motion.velocity[0] < -20) {
                if ((player.gender == 0 && anim.type == TEXTURE_ASSET_ID::MALE_RUN_1) ||
                    (player.gender == 1 && anim.type == TEXTURE_ASSET_ID::PLAYER_RUN_1)) {
                    
                    if (anim.frame == 0)
                        rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_RUN_1 : TEXTURE_ASSET_ID::PLAYER_RUN_1;
                    else if (anim.frame == 1)
                        rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_RUN_2 : TEXTURE_ASSET_ID::PLAYER_RUN_2;
                    else if (anim.frame == 2)
                        rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_RUN_3 : TEXTURE_ASSET_ID::PLAYER_RUN_3;
                }
            }

            // Jump animation
            if (motion.velocity[1] > 20) {
                if (anim.frame == 0)
                    rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_JUMP_1 : TEXTURE_ASSET_ID::PLAYER_JUMP_1;
                else if (anim.frame == 1)
                    rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_JUMP_2 : TEXTURE_ASSET_ID::PLAYER_JUMP_2;
                else if (anim.frame == 2)
                    rr.used_texture = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_JUMP_3 : TEXTURE_ASSET_ID::PLAYER_JUMP_3;
                
                // Reset animation type after jump based on gender
                anim.type = player.gender == 0 ? TEXTURE_ASSET_ID::MALE_RUN_1 : TEXTURE_ASSET_ID::PLAYER_RUN_1;
            }
        }
    }

    // boss enemy animations walking and shooting
    for (Entity enemyEntity : registry.enemies.entities) {
        Enemy& enemy = registry.enemies.get(enemyEntity);
        if (!enemy.is_boss)
            continue; // skip non dog boss enemies, should consider what happens if we add more
                      // bosses

        // Make sure the enemy has an animation component
        if (!registry.animations.has(enemyEntity))
            continue;

        Animation& anim = registry.animations.get(enemyEntity);
        Motion& motion = registry.motions.get(enemyEntity);
        anim.acc += elapsed_ms;

        if (anim.acc >= ANIMATION_FRAME_TIME) {
            anim.acc -= ANIMATION_FRAME_TIME;

            // shooting animation 1-9 frames
            if ((int)anim.type >= (int)TEXTURE_ASSET_ID::DOG_SHOOT_1
                && (int)anim.type <= (int)TEXTURE_ASSET_ID::DOG_SHOOT_9) {
                // Dont move while shooting
                motion.velocity = { 0, 0 };
                // also disable tracking cause tracking causes the boss to move
                enemy.has_tracking = false;

                if (anim.frame
                    < ((int)TEXTURE_ASSET_ID::DOG_SHOOT_9 - (int)TEXTURE_ASSET_ID::DOG_SHOOT_1)) {
                    anim.frame++;
                    registry.renderRequests.get(enemyEntity).used_texture
                        = static_cast<TEXTURE_ASSET_ID>(
                            (int)TEXTURE_ASSET_ID::DOG_SHOOT_1 + anim.frame);
                } else {
                    // If shooting animation done
                    // Check if the boss is facing the player
                    // shoot in player direction
                    Entity playerEntity = registry.players.entities[0]; // assume one player
                    Motion& playerMotion = registry.motions.get(playerEntity);
                    bool facingPlayer = false;
                    if (motion.scale.x > 0 && playerMotion.position.x > motion.position.x)
                        facingPlayer = true;
                    else if (motion.scale.x < 0 && playerMotion.position.x < motion.position.x)
                        facingPlayer = true;

                    // Still facing player then shoot
                    if (facingPlayer) {
                        float margin = 80.0f;
                        vec2 offset = (motion.scale.x > 0) ? vec2(margin, -10) : vec2(-margin, -10);
                        vec2 projectilePos = motion.position + offset;
                        vec2 projectileVelocity
                            = (motion.scale.x > 0) ? vec2(200, 0) : vec2(-200, 0);
                        // std::cout << motion.scale.x << "shoot it" << std::endl;
                        createProjectile(projectilePos, vec2(29, 29), projectileVelocity, 2, true,
                            PROJECTILE_DAMAGE);
                    }

                    // Go back to walking animation
                    anim.type = TEXTURE_ASSET_ID::DOG_WALK_1;
                    anim.frame = 0;
                    enemy.has_tracking = true;
                    registry.renderRequests.get(enemyEntity).used_texture
                        = TEXTURE_ASSET_ID::DOG_WALK_1;
                }
            } else {
                anim.frame = (anim.frame + 1) % 9;
                registry.renderRequests.get(enemyEntity).used_texture
                    = static_cast<TEXTURE_ASSET_ID>((int)TEXTURE_ASSET_ID::DOG_WALK_1 + anim.frame);

                Entity playerEntity = registry.players.entities[0];
                Motion& playerMotion = registry.motions.get(playerEntity);
                float distance = glm::distance(playerMotion.position, motion.position);

                // Within 500 units then shoot
                if (distance < 500.0f) {
                    bool facingPlayer = false;
                    if (motion.scale.x > 0 && playerMotion.position.x > motion.position.x)
                        facingPlayer = true;
                    else if (motion.scale.x < 0 && playerMotion.position.x < motion.position.x)
                        facingPlayer = true;

                    // Shoot player if facing player
                    if (facingPlayer) {
                        // start shooting animation
                        anim.type = TEXTURE_ASSET_ID::DOG_SHOOT_1;
                        anim.frame = 0;
                        registry.renderRequests.get(enemyEntity).used_texture
                            = TEXTURE_ASSET_ID::DOG_SHOOT_1;
                    }
                }
            }
        }
    }
}
