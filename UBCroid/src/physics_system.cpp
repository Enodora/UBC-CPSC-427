// internal
#include <cmath>
#include "physics_system.hpp"
#include "world_init.hpp"
#include <iostream>

// aabb collision
vec2 aabbCollides(const Motion &m1, const Motion &m2)
{
    float playerHalfW = fabs(m1.scale.x) / 2.0f;
    float playerHalfH = fabs(m1.scale.y) / 2.0f;
    float envHalfW = fabs(m2.scale.x) / 2.0f;
    float envHalfH = fabs(m2.scale.y) / 2.0f;

    float playerLeft = m1.position.x - playerHalfW;
    float playerRight = m1.position.x + playerHalfW;
    float playerTop = m1.position.y - playerHalfH;
    float playerBottom = m1.position.y + playerHalfH;

    float envLeft = m2.position.x - envHalfW;
    float envRight = m2.position.x + envHalfW;
    float envTop = m2.position.y - envHalfH;
    float envBottom = m2.position.y + envHalfH;

    float overlapX = std::min(playerRight, envRight) - std::max(playerLeft, envLeft);
    float overlapY = std::min(playerBottom, envBottom) - std::max(playerTop, envTop);

    return vec2{overlapX, overlapY};
}

// Returns the local bounding coordinates scaled by the current size of the entity
vec2 get_bounding_box(const Motion &motion)
{
    // abs is to avoid negative scale due to the facing direction.
    return {abs(motion.scale.x), abs(motion.scale.y)};
}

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

            vec2 overlap = aabbCollides(motion_i, motion_j);
            if (overlap.x > 0 && overlap.y > 0)
            {
                Entity entity_j = motion_container.entities[j];
                // Add collision event
                registry.collisions.emplace_with_duplicates(entity_i, entity_j);
                std::cout << "Collided" << std::endl;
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
        bool A_isEnv = registry.environments.has(entityA);
        bool B_isPlayer = registry.players.has(entityB);
        bool B_isEnv = registry.environments.has(entityB);

        if ((A_isPlayer && B_isEnv) || (B_isPlayer && A_isEnv))
        {
            Entity playerEntity, envEntity;
            if (A_isPlayer)
            {
                playerEntity = entityA;
                envEntity = entityB;
            }
            else
            {
                playerEntity = entityB;
                envEntity = entityA;
            }

            Motion &playerMotion = registry.motions.get(playerEntity);
            Motion &envMotion = registry.motions.get(envEntity);

            vec2 overlap = aabbCollides(playerMotion, envMotion);
            if (overlap.x > 0 && overlap.y > 0)
            {
                if (overlap.x < overlap.y)
                {
                    if (playerMotion.position.x < envMotion.position.x)
                    {
                        playerMotion.position.x -= overlap.x;
                    }
                    else
                    {
                        playerMotion.position.x += overlap.x;
                    }
                    playerMotion.velocity.x = 0;
                }
                else
                {
                    if (playerMotion.position.y < envMotion.position.y)
                    {
                        playerMotion.position.y -= overlap.y;
                        playerMotion.velocity.y = 0;

                        registry.players.get(playerEntity).on_ground = true;
                        registry.players.get(playerEntity).jump_timer = 0.f;
                    }
                    else
                    {
                        playerMotion.position.y += overlap.y;
                        playerMotion.velocity.y = 0;
                    }
                }
            }
        }
    }

    // Clear collisions after processing
    registry.collisions.clear();
}
