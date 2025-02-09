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
    // Apply Gravity to all entities
    auto &motion_registry = registry.motions;
    for (uint i = 0; i < motion_registry.size(); i++)
    {
        Motion &motion = motion_registry.components[i];
        Entity currentEntity = motion_registry.entities[i];

        if (!registry.players.has(currentEntity))
        {
            motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
        }

        motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;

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

    // check for collisions between all moving entities
    ComponentContainer<Motion> &motion_container = registry.motions;
    for (uint i = 0; i < motion_container.components.size(); i++)
    {
        Motion &motion_i = motion_container.components[i];
        Entity entity_i = motion_container.entities[i];

        // note starting j at i+1 to compare all (i,j) pairs only once (and to not compare with itself)
        for (uint j = i + 1; j < motion_container.components.size(); j++)
        {
            Motion &motion_j = motion_container.components[j];
            if (aabbCollides(motion_i, motion_j))
            {
                Entity entity_j = motion_container.entities[j];
                // Create a collisions event
                // We are abusing the ECS system a bit in that we potentially insert muliple collisions for the same entity
                // CK: why the duplication, except to allow searching by entity_id
                registry.collisions.emplace_with_duplicates(entity_i, entity_j);
                // registry.collisions.emplace_with_duplicates(entity_j, entity_i);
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
        Entity a = collision_container.entities[i];
        Motion &a_motion = registry.motions.get(a);
        Entity b = collision_container.components[i].other;
        Motion &b_motion = registry.motions.get(b);

        // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        // PLAYER vs GROUND/WALL
        // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        if (registry.players.has(a) && registry.environments.has(b))
        {
            // GROUND COLLISION
            Player &player = registry.players.get(a);
            // If the player is below the ground
            if (a_motion.position.y > b_motion.position.y)
            {
                player.jump_timer = 0.f;
            }
            // If the player is on the ground
            else if (a_motion.position.y < b_motion.position.y)
            {
                player.on_ground = true;
                a_motion.position.y = a_motion.position.y - a_motion.scale.y / 2.f;
            }
            // WALL COLLISION
            // If the player is right of the wall
            if (a_motion.position.x > b_motion.position.x)
            {
                a_motion.position.x = a_motion.position.x + a_motion.scale.x;
            }
            // If the player is left of the wall
            else
            {
                a_motion.position.x = a_motion.position.x - a_motion.scale.x;
            }
        }
        else if (registry.players.has(b) && registry.environments.has(a))
        {
            Player &player = registry.players.get(b);
            if ((b_motion.position.y) > a_motion.position.y + a_motion.scale.y) // If the player is below the ground
            {
                player.jump_timer = 0.f;
            }
            else if ((b_motion.position.y + b_motion.scale.y) < a_motion.position.y) // If the player is on the ground
            {
                player.on_ground = true;
                b_motion.position.y = a_motion.position.y - a_motion.scale.y / 2.f - b_motion.scale.y / 2.f;
            }
            if (b_motion.position.x > a_motion.position.x + a_motion.scale.x) // If the player is right of the wall
            {
                std::cout << "colling with wall on the left" << std::endl;
                b_motion.position.x = a_motion.position.x + a_motion.scale.x;
            }
            // else if (b_motion.position.x < a_motion.position.x) // If the player is left of the wall
            // {
            //     b_motion.position.x = a_motion.scale.x - b_motion.scale.x;
            // }
        }
    }
}