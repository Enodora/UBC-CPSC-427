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

// collision detection with static objects, wall/ground
void handleStaticCollisions()
{
    // ground collision
    for (Entity dynamicEntity : registry.motions.entities)
    {
        if (!registry.grounds.has(dynamicEntity) && !registry.walls.has(dynamicEntity))
        {
            Motion &dybamicMotion = registry.motions.get(dynamicEntity);

            for (Entity groundEntity : registry.grounds.entities)
            {
                Motion &groundMotion = registry.motions.get(groundEntity);
                if (aabbCollides(dybamicMotion, groundMotion))
                {
                    float groundTop = groundMotion.position.y - fabs(groundMotion.scale.y) / 2.0f;
                    float dynHalfHeight = fabs(dybamicMotion.scale.y) / 2.0f;
                    if (dybamicMotion.position.y + dynHalfHeight > groundTop)
                    {
                        dybamicMotion.position.y = groundTop - dynHalfHeight;
                        dybamicMotion.velocity.y = 0;
                    }
                }
            }

            // wall collision
            for (Entity wallEntity : registry.walls.entities)
            {
                Motion &wallMotion = registry.motions.get(wallEntity);
                if (aabbCollides(dybamicMotion, wallMotion))
                {
                    float wallLeft = wallMotion.position.x - fabs(wallMotion.scale.x) / 2.0f;
                    float wallRight = wallMotion.position.x + fabs(wallMotion.scale.x) / 2.0f;
                    float dynHalfWidth = fabs(dybamicMotion.scale.x) / 2.0f;

                    // left side collision
                    if (dybamicMotion.position.x < wallMotion.position.x && (dybamicMotion.position.x + dynHalfWidth > wallLeft))
                    {
                        dybamicMotion.position.x = wallLeft - dynHalfWidth;
                        dybamicMotion.velocity.x = 0;
                    }

                    // right side collision
                    else if (dybamicMotion.position.x > wallMotion.position.x && (dybamicMotion.position.x - dynHalfWidth < wallRight))
                    {
                        dybamicMotion.position.x = wallRight + dynHalfWidth;
                        dybamicMotion.velocity.x = 0;
                    }
                }
            }
        }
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
bool collides(const Motion &motion1, const Motion &motion2)
{
    vec2 dp = motion1.position - motion2.position;
    float dist_squared = dot(dp, dp);
    const vec2 other_bonding_box = get_bounding_box(motion1) / 2.f;
    const float other_r_squared = dot(other_bonding_box, other_bonding_box);
    const vec2 my_bonding_box = get_bounding_box(motion2) / 2.f;
    const float my_r_squared = dot(my_bonding_box, my_bonding_box);
    const float r_squared = max(other_r_squared, my_r_squared);
    if (dist_squared < r_squared)
        return true;
    return false;
}

void PhysicsSystem::step()
{
	// Apply Gravity to all entities
	auto &motion_registry = registry.motions;
	for (uint i = 0; i < motion_registry.size(); i++) {
        Motion &motion = motion_registry.components[i];
        Entity currentEntity = motion_registry.entities[i];
    
        if (!registry.players.has(currentEntity)) {
            motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
        }
    
        motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
    
        if (registry.players.has(currentEntity)) {
            Player &player = registry.players.get(currentEntity);
            if (player.jump_timer <= 0) {
                motion.velocity.y = GRAVITY;
            } else {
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
			if (collides(motion_i, motion_j))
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
void PhysicsSystem::handleStaticCollisions() {
    for (Entity e : registry.motions.entities) {
        Motion &motion = registry.motions.get(e);
        
        float halfWidth = motion.scale.x * 0.5f;
        float halfHeight = motion.scale.y * 0.5f;
        
        const float leftWall = 0.f;
        const float rightWall = WINDOW_WIDTH_PX;
        
        const float groundY = WINDOW_HEIGHT_PX - 40.f;
        
        if (motion.position.x - halfWidth < leftWall) {
            motion.position.x = leftWall + halfWidth;
            motion.velocity.x = 0.f;  
        }
        motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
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
            if (collides(motion_i, motion_j))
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
        // PLAYER vs GROUND
        // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        if (registry.players.has(a) && registry.grounds.has(b))
        {
            std::cout << "Colliding with a ground player a" << std::endl;
            Player &player = registry.players.get(a);
            if (a_motion.position.y > b_motion.position.y) // If the player is below the ground
            {
                player.jump_timer = 0.f;
            }
            else // If the player is on the ground
            {
                player.on_ground = true;
                a_motion.position.y = b_motion.position.y - b_motion.scale.y / 2.f;
            }
        }
        else if (registry.players.has(b) && registry.grounds.has(a))
        {
            std::cout << "Colliding with a ground player b" << std::endl;
            Player &player = registry.players.get(b);
            if (b_motion.position.y > a_motion.position.y) // If the player is below the ground
            {
                player.jump_timer = 0.f;
            }
            else // If the player is on the ground
            {
                std::cout << "If the player is on the ground" << std::endl;
                player.on_ground = true;
                b_motion.position.y = a_motion.position.y - a_motion.scale.y / 2.f;
            }
        }

        // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        // PLAYER vs WALL
        // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
        if (registry.players.has(a) && registry.walls.has(b))
        {
            if (a_motion.position.x > b_motion.position.x) // If the player is right of the wall
            {
                a_motion.position.x = b_motion.position.x + b_motion.scale.x;
            }
            else // If the player is left of the wall
            {
                a_motion.position.x = b_motion.position.x - b_motion.scale.x;
            }
        }
        else if (registry.players.has(b) && registry.walls.has(a))
        {
            if (b_motion.position.x > a_motion.position.x) // If the player is right of the wall
            {
                b_motion.position.x = a_motion.position.x + a_motion.scale.x / 2.f;
            }
            else // If the player is left of the wall
            {
                b_motion.position.x = a_motion.position.x - a_motion.scale.x / 2.f;
            }
        }
    }
}
