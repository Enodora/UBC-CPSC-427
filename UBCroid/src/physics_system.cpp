// File: physics_system.cpp
#include "physics_system.hpp"
#include "world_init.hpp"
#include <cmath>

#include "world_system.hpp"

#include <cstdlib>
#include <algorithm>

#include <iostream>
#include <limits>
#include <vector>
#include <cassert>

static float getRandomMultiplier() {
  return 0.5f + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (2.0f - 0.5f)));
}

vec2 aabbCollides(const Motion &m1, const Motion &m2)
{
  float halfW1 = fabs(m1.scale.x) / 2.0f;
  float halfH1 = fabs(m1.scale.y) / 2.0f;
  float halfW2 = fabs(m2.scale.x) / 2.0f;
  float halfH2 = fabs(m2.scale.y) / 2.0f;

  float left1   = m1.position.x - halfW1;
  float right1  = m1.position.x + halfW1;
  float top1    = m1.position.y - halfH1;
  float bottom1 = m1.position.y + halfH1;

  float left2   = m2.position.x - halfW2;
  float right2  = m2.position.x + halfW2;
  float top2    = m2.position.y - halfH2;
  float bottom2 = m2.position.y + halfH2;

  float overlapX = std::min(right1, right2) - std::max(left1, left2);
  float overlapY = std::min(bottom1, bottom2) - std::max(top1, top2);

  return vec2{overlapX, overlapY};
}

vec2 get_bounding_box(const Motion &motion)
{
  return { fabs(motion.scale.x), fabs(motion.scale.y) };
}


float getRandomMultiplier()
{
  return 0.5f + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (2.0f - 0.5f)));
}

static std::vector<vec2> transformTexturedMeshToWorld(const std::vector<TexturedVertex>& vertices, const Motion& motion) {
    std::vector<vec2> worldVertices;
    worldVertices.reserve(vertices.size());
    float radians = motion.angle * (M_PI / 180.0f);
    mat3 scaleMatrix = {
        { motion.scale.x, 0.f, 0.f },
        { 0.f, motion.scale.y, 0.f },
        { 0.f, 0.f, 1.f }
    };
    mat3 rotationMatrix = {
        { cosf(radians), sinf(radians), 0.f },
        { -sinf(radians), cosf(radians), 0.f },
        { 0.f, 0.f, 1.f }
    };
    mat3 translationMatrix = {
        { 1.f, 0.f, 0.f },
        { 0.f, 1.f, 0.f },
        { motion.position.x, motion.position.y, 1.f }
    };
    mat3 transformationMatrix = translationMatrix * rotationMatrix * scaleMatrix;
    for (const auto& vertex : vertices)
    {
         vec3 localPos = { vertex.position.x, vertex.position.y, 1.f };
         vec3 transformedPos = transformationMatrix * localPos;
         worldVertices.emplace_back(transformedPos.x, transformedPos.y);
    }
    return worldVertices;
}

static std::vector<vec2> transformMeshToWorld(const Mesh &mesh, const Motion &motion) {
    std::vector<vec2> worldVertices;
    worldVertices.reserve(mesh.vertices.size());
    float radians = motion.angle * (M_PI / 180.0f);
    mat3 scaleMatrix = {
        { motion.scale.x, 0.f, 0.f },
        { 0.f, motion.scale.y, 0.f },
        { 0.f, 0.f, 1.f }
    };
    mat3 rotationMatrix = {
        { cosf(radians), sinf(radians), 0.f },
        { -sinf(radians), cosf(radians), 0.f },
        { 0.f, 0.f, 1.f }
    };
    mat3 translationMatrix = {
        { 1.f, 0.f, 0.f },
        { 0.f, 1.f, 0.f },
        { motion.position.x, motion.position.y, 1.f }
    };
    mat3 transformationMatrix = translationMatrix * rotationMatrix * scaleMatrix;
    for (const auto &vertex : mesh.vertices) {
         vec3 localPos = { vertex.position.x, vertex.position.y, 1.f };
         vec3 transformedPos = transformationMatrix * localPos;
         worldVertices.emplace_back(transformedPos.x, transformedPos.y);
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
    return true;
}

void PhysicsSystem::step()
{
  auto &motion_registry = registry.motions;
  const float MAX_VELOCITY = 75.0f;
  for (uint i = 0; i < motion_registry.size(); i++) {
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
    }<<
    if (!WorldSystem::tutorial)
    {
      if (registry.enemies.has(currentEntity)) 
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
          if (motion.velocity.x > 0) {
              motion.scale.x = -fabs(motion.scale.x);
          }
          else if (motion.velocity.x < 0) {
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
}


void PhysicsSystem::handleStaticCollisions()
{
    ComponentContainer<Collision> &collision_container = registry.collisions;
    for (uint i = 0; i < collision_container.components.size(); i++) {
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
            Motion &envMotion    = registry.motions.get(envEntity);
            
            vec2 overlap = aabbCollides(playerMotion, envMotion);
            if (overlap.x > 0 && overlap.y > 0) 
            {
                // std::cout << "Player-AABB overlap with environment detected.\n";
                bool hasPlayerMesh = registry.meshPtrs.has(playerEntity);
                bool hasEnvMesh    = registry.meshPtrs.has(envEntity);
                if (hasPlayerMesh && hasEnvMesh) {
                    Mesh* meshPlayer = registry.meshPtrs.get(playerEntity);
                    Mesh* meshEnv    = registry.meshPtrs.get(envEntity);
                    
                    std::vector<vec2> polyP, polyEnv;
                    RenderRequest rrPlayer = registry.renderRequests.get(playerEntity);
                    RenderRequest rrEnv    = registry.renderRequests.get(envEntity);
                    
                    if (rrPlayer.used_geometry == GEOMETRY_BUFFER_ID::TRIANGLE) {
                        polyP = transformTexturedMeshToWorld(
                                  *reinterpret_cast<const std::vector<TexturedVertex>*>(&meshPlayer->vertices),
                                  playerMotion);
                    } else {
                        polyP = transformMeshToWorld(*meshPlayer, playerMotion);
                    }
                    
                    if (rrEnv.used_geometry == GEOMETRY_BUFFER_ID::TRIANGLE) {
                        polyEnv = transformTexturedMeshToWorld(
                                  *reinterpret_cast<const std::vector<TexturedVertex>*>(&meshEnv->vertices),
                                  envMotion);
                    } else {
                        polyEnv = transformMeshToWorld(*meshEnv, envMotion);
                    }
                    
                    vec2 mtv(0.f);
                    if (polygonCollidesSAT(polyP, polyEnv, mtv)) {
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
            if (A_isEnemy) {
                enemyEntity = entityA;
                envEntity = entityB;
            } else {
                enemyEntity = entityB;
                envEntity = entityA;
            }
            Motion &enemyMotion = registry.motions.get(enemyEntity);
            Motion &envMotion   = registry.motions.get(envEntity);
            
            vec2 overlap = aabbCollides(enemyMotion, envMotion);
            if (overlap.x > 0 && overlap.y > 0) {
                bool hasEnemyMesh = registry.meshPtrs.has(enemyEntity);
                bool hasEnvMesh   = registry.meshPtrs.has(envEntity);
                if (hasEnemyMesh && hasEnvMesh) {
                    Mesh* meshEnemy = registry.meshPtrs.get(enemyEntity);
                    Mesh* meshEnv   = registry.meshPtrs.get(envEntity);
                    
                    std::vector<vec2> polyEnemy, polyEnv;
                    RenderRequest rrEnemy = registry.renderRequests.get(enemyEntity);
                    RenderRequest rrEnv   = registry.renderRequests.get(envEntity);
                    
                    if (rrEnemy.used_geometry == GEOMETRY_BUFFER_ID::TRIANGLE) {
                        polyEnemy = transformTexturedMeshToWorld(
                                       *reinterpret_cast<const std::vector<TexturedVertex>*>(&meshEnemy->vertices),
                                       enemyMotion);
                    } else {
                        polyEnemy = transformMeshToWorld(*meshEnemy, enemyMotion);
                    }
                    
                    if (rrEnv.used_geometry == GEOMETRY_BUFFER_ID::TRIANGLE) {
                        polyEnv = transformTexturedMeshToWorld(
                                     *reinterpret_cast<const std::vector<TexturedVertex>*>(&meshEnv->vertices),
                                     envMotion);
                    } else {
                        polyEnv = transformMeshToWorld(*meshEnv, envMotion);
                    }
                    
                    vec2 mtv(0.f);
                    if (polygonCollidesSAT(polyEnemy, polyEnv, mtv)) {
                        enemyMotion.position += mtv;
                        enemyMotion.velocity = vec2(0.f, 0.f);
                    }
                } else {
                    if (overlap.x < overlap.y) {
                        if (enemyMotion.position.x < envMotion.position.x)
                            enemyMotion.position.x -= overlap.x;
                        else
                            enemyMotion.position.x += overlap.x;
                        enemyMotion.velocity.x = 0;
                    } else {
                        if (enemyMotion.position.y < envMotion.position.y)
                            enemyMotion.position.y -= overlap.y;
                        else
                            enemyMotion.position.y += overlap.y;
                        enemyMotion.velocity.y = 0;
                    }
                }
            }
        }
    }
}
