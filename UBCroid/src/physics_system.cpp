// internal
#include "physics_system.hpp"
#include "world_init.hpp"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#include <limits>

static float getRandomMultiplier() {
  return 0.5f + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (2.0f - 0.5f)));
}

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

static std::vector<vec2> transformMeshToWorld(const Mesh& mesh, const Motion& motion) {
    std::vector<vec2> worldVertices;
    worldVertices.reserve(mesh.vertices.size());

    float radians = motion.angle * (M_PI / 180.0f);
    float cosTheta = cosf(radians);
    float sinTheta = sinf(radians);

    mat3 scaleMatrix = {
        { motion.scale.x, 0.f, 0.f },
        { 0.f, motion.scale.y, 0.f },
        { 0.f, 0.f, 1.f }
    };

    mat3 rotationMatrix = {
        {  cosTheta,  sinTheta, 0.f },
        { -sinTheta,  cosTheta, 0.f },
        { 0.f, 0.f, 1.f }
    };

    mat3 translationMatrix = {
        { 1.f, 0.f, 0.f },
        { 0.f, 1.f, 0.f },
        { motion.position.x, motion.position.y, 1.f }
    };

    mat3 transformationMatrix = translationMatrix * rotationMatrix * scaleMatrix;

    // i apply transformation to each vertex
    for (const auto& vertex : mesh.vertices)
    {
      vec3 localPos = { vertex.position.x, vertex.position.y, 1.f };
      vec3 transformedPos = transformationMatrix * localPos;

      worldVertices.emplace_back(transformedPos.x, transformedPos.y);
      // std::cout << "transformMeshToWorld: local(" << localPos.x << ", " << localPos.y  << ") -> world(" << worldPos.x << ", " << worldPos.y << ")\n";
    }

    return worldVertices;
}

static bool polygonCollidesSAT(const std::vector<vec2>& polyA, const std::vector<vec2>& polyB, vec2& outMTV)
{
    float minOverlap = std::numeric_limits<float>::infinity();
    vec2 bestAxis(0.f);

    auto computeEdgeNormal = [](const vec2& p1, const vec2& p2) {
        vec2 edge = p2 - p1;
        vec2 normal = { -edge.y, edge.x };
        float len = length(normal);
        if (len > 0.0001f)
            normal /= len;
        return normal;
    };

    auto checkEdges = [&](const std::vector<vec2>& poly) -> bool {
        for (size_t i = 0; i < poly.size(); i++) {
            const vec2& current = poly[i];
            const vec2& next    = poly[(i + 1) % poly.size()];
            vec2 axis = computeEdgeNormal(current, next);

            float minA = std::numeric_limits<float>::infinity();
            float maxA = -std::numeric_limits<float>::infinity();
            for (const auto& v : polyA) {
                float proj = dot(v, axis);
                minA = std::min(minA, proj);
                maxA = std::max(maxA, proj);
            }
            float minB = std::numeric_limits<float>::infinity();
            float maxB = -std::numeric_limits<float>::infinity();
            for (const auto& v : polyB) {
                float proj = dot(v, axis);
                minB = std::min(minB, proj);
                maxB = std::max(maxB, proj);
            }
            if (maxA < minB || maxB < minA) {
                return false; 
            } else {
                float overlapA = maxA - minB;
                float overlapB = maxB - minA;
                float overlap = (overlapA < overlapB) ? overlapA : overlapB;
                if (overlap < minOverlap) {
                    minOverlap = overlap;
                    bestAxis = axis;
                }
            }
        }
        return true;
    };

    if (!checkEdges(polyA)) return false;
    if (!checkEdges(polyB)) return false;

    vec2 centerA(0.f), centerB(0.f);
    for (const auto& v : polyA) {
        centerA += v;
    }
    centerA /= static_cast<float>(polyA.size());
    for (const auto& v : polyB) {
        centerB += v;
    }
    centerB /= static_cast<float>(polyB.size());

    vec2 dir = centerB - centerA;
    if (dot(dir, bestAxis) < 0.f) {
        bestAxis = -bestAxis;
    }
    outMTV = bestAxis * minOverlap;

    // std::cout << "[polygonCollidesSAT: minOverlap = " << minOverlap << ", bestAxis = (" << bestAxis.x << ", " << bestAxis.y << ")\n";

    return true;
}

void PhysicsSystem::step()
{
  auto &motion_registry = registry.motions;
  const float MAX_VELOCITY = 75.0f;
  for (uint i = 0; i < motion_registry.size(); i++) {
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
        motion.velocity.y += GRAVITY_ACCELERATION * elapsed_ms / 1000.f;
      }
      else
      {
        motion.velocity.y -= JUMP_ACCELERATION * elapsed_ms / 1000.f;
        player.jump_timer -= elapsed_ms / 1000.f;
      }
    }
    else if (registry.enemies.has(currentEntity))
    {
        Enemy &enemy = registry.enemies.get(currentEntity);
        // For normal enemies that have tracking (and are not bosses), skip gravity.
        if (enemy.has_tracking && !enemy.is_boss)
        {
            continue;
        }

        // add gravity to boss enemies
        // TODO: fix but where tracking overrides this gravity
        motion.velocity.y += GRAVITY_ACCELERATION * elapsed_ms / 1000.f;
        
        // Existing movement bounds handling:
        if (std::abs(motion.position.x - motion.init_position.x) > motion.travel_dist.x) {
            motion.velocity.x = -motion.velocity.x * getRandomMultiplier();
            motion.velocity.x = std::copysign(std::fmin(std::abs(motion.velocity.x), MAX_VELOCITY), motion.velocity.x);
        }
        if (std::abs(motion.position.y - motion.init_position.y) > motion.travel_dist.y) {
            motion.velocity.y = -motion.velocity.y * getRandomMultiplier();
            motion.velocity.y = std::copysign(std::fmin(std::abs(motion.velocity.y), MAX_VELOCITY), motion.velocity.y);
        }

        // Make boss face correct direction
        if (enemy.is_boss) {
            if (motion.velocity.x > 0)
                motion.scale.x = -fabs(motion.scale.x);
            else if (motion.velocity.x < 0)
                motion.scale.x = fabs(motion.scale.x);
        }
    }

        // add gravity to boss enemies
        // TODO: fix but where tracking overrides this gravity
        motion.velocity.y += GRAVITY_ACCELERATION * elapsed_ms / 1000.f;
        
        // Existing movement bounds handling:
        if (std::abs(motion.position.x - motion.init_position.x) > motion.travel_dist.x) {
            motion.velocity.x = -motion.velocity.x * getRandomMultiplier();
            motion.velocity.x = std::copysign(std::fmin(std::abs(motion.velocity.x), MAX_VELOCITY), motion.velocity.x);
        }
        if (std::abs(motion.position.y - motion.init_position.y) > motion.travel_dist.y) {
            motion.velocity.y = -motion.velocity.y * getRandomMultiplier();
            motion.velocity.y = std::copysign(std::fmin(std::abs(motion.velocity.y), MAX_VELOCITY), motion.velocity.y);
        }

        // Make boss face correct direction
        if (enemy.is_boss) {
            if (motion.velocity.x > 0)
                motion.scale.x = -fabs(motion.scale.x);
            else if (motion.velocity.x < 0)
                motion.scale.x = fabs(motion.scale.x);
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
        bool B_isPlayer = registry.players.has(entityB);
        bool A_isEnemy  = registry.enemies.has(entityA);
        bool B_isEnemy  = registry.enemies.has(entityB);
        bool A_isEnv    = registry.environments.has(entityA);
        bool B_isEnv    = registry.environments.has(entityB);
        
        if ((A_isPlayer && B_isEnv) || (B_isPlayer && A_isEnv)) {
            Entity playerEntity = A_isPlayer ? entityA : entityB;
            Entity envEntity    = A_isPlayer ? entityB : entityA;
            
            Motion &playerMotion = registry.motions.get(playerEntity);
            Motion &envMotion = registry.motions.get(envEntity);
            
            vec2 overlap = aabbCollides(playerMotion, envMotion);
            if (overlap.x > 0 && overlap.y > 0) 
            {
                // std::cout << "Player-AABB overlap with environment detected.\n";
                
                bool hasPlayerMesh = registry.meshPtrs.has(playerEntity);
                bool hasEnvMesh    = registry.meshPtrs.has(envEntity);
                if (hasPlayerMesh && hasEnvMesh) {
                    Mesh* meshPlayer  = registry.meshPtrs.get(playerEntity);
                    Mesh* meshEnv= registry.meshPtrs.get(envEntity);
                    
                    std::vector<vec2> polyP   = transformMeshToWorld(*meshPlayer, playerMotion);
                    std::vector<vec2> polyEnv = transformMeshToWorld(*meshEnv, envMotion);
                    
                    vec2 mtv(0.f);
                    bool hit = polygonCollidesSAT(polyP, polyEnv, mtv);
                    if (hit) {
                        // std::cout << "Player SAT collision: MTV=(" << mtv.x << ", " << mtv.y << ")\n";
                        playerMotion.position += mtv;
                        playerMotion.velocity = vec2(0.f, 0.f);
                    }
                } else {
                    if (overlap.x < overlap.y) {
                        if (playerMotion.position.x < envMotion.position.x)
                            playerMotion.position.x -= overlap.x;
                        else
                            playerMotion.position.x += overlap.x;
                        playerMotion.velocity.x = 0;
                    } else {
                        if (playerMotion.position.y < envMotion.position.y) {
                            playerMotion.position.y -= overlap.y;
                            playerMotion.velocity.y = 0;
                            registry.players.get(playerEntity).on_ground = true;
                            registry.players.get(playerEntity).jump_timer = 0.f;
                        } else {
                            playerMotion.position.y += overlap.y;
                            playerMotion.velocity.y = 0;
                        }
                    }
                }
            }
        }
        
        if ((A_isEnemy && B_isEnv) || (B_isEnemy && A_isEnv)) {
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
          if (overlap.x > 0 && overlap.y > 0) {
            // std::cout << "Enemy-AABB overlap with environment detected.\n";
            
            bool hasEnemyMesh = registry.meshPtrs.has(enemyEntity);
            bool hasEnvMesh   = registry.meshPtrs.has(envEntity);
            if (hasEnemyMesh && hasEnvMesh) {
                Mesh* meshEntity  = registry.meshPtrs.get(enemyEntity);
                Mesh* meshEnv= registry.meshPtrs.get(envEntity);
                
                std::vector<vec2> polyE   = transformMeshToWorld(*meshEntity, enemyMotion);
                std::vector<vec2> polyEnv = transformMeshToWorld(*meshEnv, envMotion);
                
                vec2 mtv(0.f);
                bool hit = polygonCollidesSAT(polyE, polyEnv, mtv);
                if (hit) {
                    // std::cout << "Enemy SAT collision: MTV=(" << mtv.x << ", " << mtv.y << ")\n";
                    enemyMotion.position += mtv;
                    enemyMotion.velocity = vec2(0.f, 0.f);
                }
            } else {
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
}