// internal
#include "physics_system.hpp"
#include "world_init.hpp"
#include <cmath>
#include "world_system.hpp"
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

  float overlapX =
      std::min(playerRight, envRight) - std::max(playerLeft, envLeft);
  float overlapY =
      std::min(playerBottom, envBottom) - std::max(playerTop, envTop);

  return vec2{overlapX, overlapY};
}
// Returns the local bounding coordinates scaled by the current size of the
// entity
vec2 get_bounding_box(const Motion &motion)
{
  // abs is to avoid negative scale due to the facing direction.
  return {abs(motion.scale.x), abs(motion.scale.y)};
}
// bool collides(const Motion& motion1, const Motion& motion2)
// {
// 	vec2 dp = motion1.position - motion2.position;
// 	float dist_squared = dot(dp,dp);
// 	const vec2 other_bonding_box = get_bounding_box(motion1) / 2.f;
// 	const float other_r_squared = dot(other_bonding_box, other_bonding_box);
// 	const vec2 my_bonding_box = get_bounding_box(motion2) / 2.f;
// 	const float my_r_squared = dot(my_bonding_box, my_bonding_box);
// 	const float r_squared = max(other_r_squared, my_r_squared);
// 	if (dist_squared < r_squared)
// 		return true;
// 	return false;
// }

float getRandomMultiplier()
{
  return 0.5f + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (2.0f - 0.5f)));
}
void PhysicsSystem::step()
{
  auto &motion_registry = registry.motions;
  const float MAX_VELOCITY = 75.0f;
  for (uint i = 0; i < motion_registry.size(); i++)
  {
    Motion &motion = motion_registry.components[i];

    // Update position based on velocity for all entities (including the player)
    Entity currentEntity = motion_registry.entities[i];
    if (registry.enemies.has(currentEntity))
    {
      if (!WorldSystem::tutorial)
      {
        motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
        motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
      }
    }
    else if (registry.players.has(currentEntity))
    {
      if (WorldSystem::tutorial)
      {
        motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
        motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
        if (motion.position.x > 300)
        {
          motion.position.x = 300;
        }
      }
      else
      {
        motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
        motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
      }
    }
    else
    {
      motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
      motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
    }

    // For players, apply gravity if the jump timer has expired
    if (registry.players.has(currentEntity))
    {
      Player &player = registry.players.get(currentEntity);
      if (player.jump_timer <= 0)
      {
        motion.velocity.y += GRAVITY_ACCELERATION * elapsed_ms / 1000.f;
      }
      else
      {
        motion.velocity.y -= JUMP_ACCELERATION * elapsed_ms / 1000.f;
        player.jump_timer -= elapsed_ms / 1000.f;
      }
    }
    if (!WorldSystem::tutorial)
    {
      if (registry.enemies.has(currentEntity))
      {

        // Entity player = registry.players.entities[0];
        // Motion &player_motion = registry.motions.get(player);
        //
        // float bullet_speed = 300.0f;
        // vec2 bullet_velocity;
        // vec2 offset = vec2(0.0f);
        // float offsetAmount = 5.0f;

        // if (player_motion.scale.x < 0)
        // {
        // 	bullet_velocity = vec2(-bullet_speed, 0.0f);
        // 	offset = vec2(-offsetAmount, 0.0f);
        // }
        // else
        // {
        // 	bullet_velocity = vec2(bullet_speed, 0.0f);
        // 	offset = vec2(offsetAmount, 0.0f);
        // }

        // vec2 bullet_size = vec2(10.f, 10.f);
        // createProjectile(player_motion.position + offset, bullet_size, bullet_velocity, 0);

        Enemy &enemy = registry.enemies.get(currentEntity);
        // Motion &enemy_motion = registry.motions.get(currentEntity);
        // float dist = distFromPlayer(player_motion.position, enemy_motion.position);
        // // Define bullet properties
        // float bullet_speed = 300.0f;
        // vec2 bullet_size = vec2(10.f, 10.f);
        // float offsetAmount = 5.0f;

        // Get the direction to the player
        // vec2 bullet_direction = velocityToPlayer(player_motion.position, enemy_motion.position);

        // // Scale it by bullet speed to get velocity
        // vec2 bullet_velocity = bullet_direction * bullet_speed;

        // // Offset bullet slightly in front of the enemy in the shooting direction
        // vec2 offset = bullet_direction * offsetAmount;

        // // Spawn the projectile
        // createProjectile(enemy_motion.position + offset, bullet_size, bullet_velocity, 1);

        if (enemy.has_tracking)
        {
          continue;
        }
        if (std::abs(motion.position.x - motion.init_position.x) > motion.travel_dist.x)
        {
          motion.velocity.x = -motion.velocity.x * getRandomMultiplier();
          motion.velocity.x = std::copysign(std::fmin(std::abs(motion.velocity.x), MAX_VELOCITY), motion.velocity.x);
        }

        if (std::abs(motion.position.y - motion.init_position.y) > motion.travel_dist.y)
        {
          motion.velocity.y = -motion.velocity.y * getRandomMultiplier();
          motion.velocity.y = std::copysign(std::fmin(std::abs(motion.velocity.y), MAX_VELOCITY), motion.velocity.y);
        }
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
      Entity entity_j = motion_container.entities[j];
      vec2 overlap = aabbCollides(motion_i, motion_j);
      if (overlap.x > 0 && overlap.y > 0)
      {
        Entity entity_j = motion_container.entities[j];

        // Add collision event
        registry.collisions.emplace_with_duplicates(entity_i, entity_j);
      }
      // }if (collides(motion_i, motion_j) && ((registry.enemies.has(entity_i)
      // && (registry.players.has(entity_j))) || (registry.enemies.has(entity_j)
      // && (registry.players.has(entity_i))))) {   std::cout << "Collided" <<
      // std::endl; 	Entity entity_j = motion_container.entities[j];
      // 	// Create a collisions event
      // 	// We are abusing the ECS system a bit in that we potentially
      // insert muliple collisions for the same entity
      // 	// CK: why the duplication, except to allow searching by
      // entity_id 	registry.collisions.emplace_with_duplicates(entity_i,
      // entity_j);
      //     registry.collisions.emplace_with_duplicates(entity_i, entity_j);
      //     ComponentContainer<Collision> &collision_container =
      //     registry.collisions; std::cout << "Collisions count: " <<
      //     collision_container.components.size() << std::endl;
      //     std::cout << "Collision Event Added: " << entity_i << " <-> " <<
      //     entity_j << std::endl;

      // 	// registry.collisions.emplace_with_duplicates(entity_j,
      // entity_i);
      // }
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
    bool A_isEnemy = registry.enemies.has(entityA);
    bool B_isEnemy = registry.enemies.has(entityB);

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

    if ((A_isEnemy && B_isEnv) || (B_isEnemy && A_isEnv))
    {
      Entity enemyEntity, envEntity;
      if (A_isEnemy)
      {
        enemyEntity = entityA;
        envEntity = entityB;
      }
      else
      {
        enemyEntity = entityB;
        envEntity = entityA;
      }
      Motion &enemyMotion = registry.motions.get(enemyEntity);
      Motion &envMotion = registry.motions.get(envEntity);

      vec2 overlap = aabbCollides(enemyMotion, envMotion);
      if (overlap.x > 0 && overlap.y > 0)
      {
        if (overlap.x < overlap.y)
        {
          if (enemyMotion.position.x < envMotion.position.x)
          {
            enemyMotion.position.x -= overlap.x;
          }
          else
          {
            enemyMotion.position.x += overlap.x;
          }
          enemyMotion.velocity.x = 0;
        }
        else
        {
          if (enemyMotion.position.y < envMotion.position.y)
          {
            enemyMotion.position.y -= overlap.y;
          }
          else
          {
            enemyMotion.position.y += overlap.y;
          }
          enemyMotion.velocity.y = 0;
        }
      }
    }
  }
}
