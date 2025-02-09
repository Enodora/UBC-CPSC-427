// internal
#include <cmath>
#include "physics_system.hpp"
#include "world_init.hpp"
#include <iostream>

// aabb collision, accurate rectangle collision detection
bool aabbCollides(const Motion &m1, const Motion &m2)
{
    float halfWidth1 = fabs(m1.scale.x) / 2.0f;
    float halfHeight1 = fabs(m1.scale.y) / 2.0f;
    float halfWidth2 = fabs(m2.scale.x) / 2.0f;
    float halfHeight2 = fabs(m2.scale.y) / 2.0f;

    float left1 = m1.position.x - halfWidth1;
    float right1 = m1.position.x + halfWidth1;
    float top1 = m1.position.y - halfHeight1;
    float bottom1 = m1.position.y + halfHeight1;

    float left2 = m2.position.x - halfWidth2;
    float right2 = m2.position.x + halfWidth2;
    float top2 = m2.position.y - halfHeight2;
    float bottom2 = m2.position.y + halfHeight2;

    if (left1 > right2 || right1 < left2 || top1 > bottom2 || bottom1 < top2)
    {
        return false;
    }
    else
    {
        return true;
    }
}

// Returns the local bounding coordinates scaled by the current size of the entity
vec2 get_bounding_box(const Motion &motion)
{
    // abs is to avoid negative scale due to the facing direction.
    return {abs(motion.scale.x), abs(motion.scale.y)};
}

// This is a SUPER APPROXIMATE check that puts a circle around the bounding boxes and sees
// if the center point of either object is inside the other's bounding-box-circle. You can
// surely implement a more accurate detection
// bool collides(const Motion &motion1, const Motion &motion2)
// {
//     // vec2 dp = motion1.position - motion2.position;
//     // float dist_squared = dot(dp, dp);
//     // const vec2 other_bonding_box = get_bounding_box(motion1) / 2.f;
//     // const float other_r_squared = dot(other_bonding_box, other_bonding_box);
//     // const vec2 my_bonding_box = get_bounding_box(motion2) / 2.f;
//     // const float my_r_squared = dot(my_bonding_box, my_bonding_box);
//     // const float r_squared = max(other_r_squared, my_r_squared);
//     // if (dist_squared < r_squared)
//     //     return true;
//     // // return false;
//     // vec2 motion1_x_range = {motion1.position.x, motion1.position.x + motion1.scale.x};
//     // vec2 motion1_y_range = {motion1.position.y, motion1.position.y + motion1.scale.y};
//     // vec2 motion2_x_range = {motion2.position.x, motion2.position.x + motion2.scale.x};
//     // vec2 motion2_y_range = {motion2.position.y, motion2.position.y + motion2.scale.y};
//     // if (motion1_x_range.x)
//     // {

//     // }
//     // motion1.position
// }

void PhysicsSystem::step()
{
    auto &motion_registry = registry.motions;
    for (uint i = 0; i < motion_registry.size(); i++)
    {
        Motion &motion = motion_registry.components[i];
        
        // Update position based on velocity for all entities (including the player)
        motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
        motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
        
        Entity currentEntity = motion_registry.entities[i];
        // For players, apply gravity if the jump timer has expired
        if (registry.players.has(currentEntity))
        {
            Player &player = registry.players.get(currentEntity);
            if (player.jump_timer <= 0)
            {
                motion.velocity.y = GRAVITY;
            }
            else
            {
                player.jump_timer -= elapsed_ms / 1000.f;
            }
        }
    }
    
    // Collision detection (using AABB)
    ComponentContainer<Motion> &motion_container = registry.motions;
    for (uint i = 0; i < motion_container.components.size(); i++)
    {
        Motion &motion_i = motion_container.components[i];
        Entity entity_i = motion_container.entities[i];
        for (uint j = i + 1; j < motion_container.components.size(); j++)
        {
            Motion &motion_j = motion_container.components[j];
            if (aabbCollides(motion_i, motion_j))
            {
                Entity entity_j = motion_container.entities[j];
                // Add collision event
                registry.collisions.emplace_with_duplicates(entity_i, entity_j);
            }
        }
    }
}


// for static collision(ground or wall)
void PhysicsSystem::handleStaticCollisions()
{
    ComponentContainer<Collision> &collision_container = registry.collisions;
    
    for (uint i = 0; i < collision_container.components.size(); i++)
    {
        Entity entityA = collision_container.entities[i];
        Entity entityB = collision_container.components[i].other;
        
        bool A_isPlayer = registry.players.has(entityA);
        bool A_isEnv    = registry.environments.has(entityA);
        bool B_isPlayer = registry.players.has(entityB);
        bool B_isEnv    = registry.environments.has(entityB);
        
        if ((A_isPlayer && B_isEnv) || (B_isPlayer && A_isEnv))
        {
            Entity playerEntity, envEntity;
            if (A_isPlayer)
            {
                playerEntity = entityA;
                envEntity    = entityB;
            }
            else
            {
                playerEntity = entityB;
                envEntity    = entityA;
            }
            
            Motion &playerMotion = registry.motions.get(playerEntity);
            Motion &envMotion    = registry.motions.get(envEntity);
            
            float playerHalfW = fabs(playerMotion.scale.x) / 2.0f;
            float playerHalfH = fabs(playerMotion.scale.y) / 2.0f;
            float envHalfW    = fabs(envMotion.scale.x) / 2.0f;
            float envHalfH    = fabs(envMotion.scale.y) / 2.0f;
            
            float playerLeft   = playerMotion.position.x - playerHalfW;
            float playerRight  = playerMotion.position.x + playerHalfW;
            float playerTop    = playerMotion.position.y - playerHalfH;
            float playerBottom = playerMotion.position.y + playerHalfH;
            
            float envLeft   = envMotion.position.x - envHalfW;
            float envRight  = envMotion.position.x + envHalfW;
            float envTop    = envMotion.position.y - envHalfH;
            float envBottom = envMotion.position.y + envHalfH;
            
            float overlapX = std::min(playerRight, envRight) - std::max(playerLeft, envLeft);
            float overlapY = std::min(playerBottom, envBottom) - std::max(playerTop, envTop);
            
            if (overlapX > 0 && overlapY > 0)
            {
                if (overlapX < overlapY)
                {
                    if (playerMotion.position.x < envMotion.position.x)
                    {
                        playerMotion.position.x -= overlapX;
                    }
                    else
                    {
                        playerMotion.position.x += overlapX;
                    }
                    playerMotion.velocity.x = 0;
                }
                else
                {
                    if (playerMotion.position.y < envMotion.position.y)
                    {
                        playerMotion.position.y -= overlapY;
                        playerMotion.velocity.y = 0;
                        
                        registry.players.get(playerEntity).on_ground = true;
                        registry.players.get(playerEntity).jump_timer = 0.f;
                    }
                    else
                    {
                        playerMotion.position.y += overlapY;
                        playerMotion.velocity.y = 0;
                    }
                }
            }
        }
    }
    
    // Clear collisions after processing
    registry.collisions.clear();
}
