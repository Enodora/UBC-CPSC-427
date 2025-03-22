// internal
#include "physics_system.hpp"
#include "world_init.hpp"
#include "world_system.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

// aabb collision
vec2 aabbCollides(const Motion& m1, const Motion& m2)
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

	return vec2 { overlapX, overlapY };
}
// Returns the local bounding coordinates scaled by the current size of the
// entity
vec2 get_bounding_box(const Motion& motion)
{
	// abs is to avoid negative scale due to the facing direction.
	return { abs(motion.scale.x), abs(motion.scale.y) };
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

// static std::vector<vec2> transformTexturedMeshToWorld(
// 	const std::vector<TexturedVertex>& vertices, const Motion& motion)
// {
// 	std::vector<vec2> worldVertices;
// 	worldVertices.reserve(vertices.size());
// 	float radians = motion.angle * (M_PI / 180.0f);
// 	mat3 scaleMatrix
// 		= { { motion.scale.x, 0.f, 0.f }, { 0.f, motion.scale.y, 0.f }, { 0.f, 0.f, 1.f } };
// 	mat3 rotationMatrix = { { cosf(radians), sinf(radians), 0.f },
// 		{ -sinf(radians), cosf(radians), 0.f }, { 0.f, 0.f, 1.f } };
// 	mat3 translationMatrix
// 		= { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, { motion.position.x, motion.position.y, 1.f } };
// 	mat3 transformationMatrix = translationMatrix * rotationMatrix * scaleMatrix;
// 	for (const auto& vertex : vertices) {
// 		vec3 localPos = { vertex.position.x, vertex.position.y, 1.f };
// 		vec3 transformedPos = transformationMatrix * localPos;
// 		worldVertices.emplace_back(transformedPos.x, transformedPos.y);
// 	}
// 	return worldVertices;
// }

// static std::vector<vec2> transformMeshToWorld(const Mesh& mesh, const Motion& motion)
// {
// 	std::vector<vec2> worldVertices;
// 	worldVertices.reserve(mesh.vertices.size());
// 	float radians = motion.angle * (M_PI / 180.0f);
// 	mat3 scaleMatrix
// 		= { { motion.scale.x, 0.f, 0.f }, { 0.f, motion.scale.y, 0.f }, { 0.f, 0.f, 1.f } };
// 	mat3 rotationMatrix = { { cosf(radians), sinf(radians), 0.f },
// 		{ -sinf(radians), cosf(radians), 0.f }, { 0.f, 0.f, 1.f } };
// 	mat3 translationMatrix
// 		= { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, { motion.position.x, motion.position.y, 1.f } };
// 	mat3 transformationMatrix = translationMatrix * rotationMatrix * scaleMatrix;
// 	for (const auto& vertex : mesh.vertices) {
// 		vec3 localPos = { vertex.position.x, vertex.position.y, 1.f };
// 		vec3 transformedPos = transformationMatrix * localPos;
// 		worldVertices.emplace_back(transformedPos.x, transformedPos.y);
// 	}
// 	return worldVertices;
// }

static bool polygonCollidesSAT(
	const std::vector<vec2>& polyA, const std::vector<vec2>& polyB, vec2& outMTV)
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
}

float getRandomMultiplier()
{
	return 0.5f + static_cast<float>(rand()) / (static_cast<float>(RAND_MAX / (2.0f - 0.5f)));
}

vec2 aabbCollidesWithBlock(const Motion& motion, const vec2& block_position, const vec2& block_size)
{

	float entity_left = motion.position.x;
	float entity_right = motion.position.x + std::abs(motion.scale.x);
	float entity_top = motion.position.y;
	float entity_bottom = motion.position.y + std::abs(motion.scale.y);
	float block_left = block_position.x;
	float block_right = block_position.x + block_size.x;
	float block_top = block_position.y;
	float block_bottom = block_position.y + block_size.y;

	float overlapX = std::min(entity_right, block_right) - std::max(entity_left, block_left);
	float overlapY = std::min(entity_bottom, block_bottom) - std::max(entity_top, block_top);

	if (overlapX > 0 && overlapY > 0) {
		return vec2 { overlapX, overlapY };
	}
	return vec2 { 0.0f, 0.0f };
}

void PhysicsSystem::step()
{
	auto& motion_registry = registry.motions;
	std::vector<vec2> env_positions;
	std::vector<vec2> env_sizes;

	float startX = ENV_BLOCK_WIDTH_PX / 2;
	float startY = ENV_BLOCK_WIDTH_PX * 29.5f;

	// floor
	for (float x = startX; x <= 1500 / 30.0f * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}
	// left wall
	for (float y = startY; y >= 0 * ENV_BLOCK_WIDTH_PX; y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ startX, y });
	}

	// ceiling
	for (float x = startX; x <= 1500 / 30.0f * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 0.5 });
	}
	// right wall
	for (float y = startY; y >= 0 * ENV_BLOCK_WIDTH_PX; y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 1500 / 30.0f * ENV_BLOCK_WIDTH_PX, y });
	}
	if (WorldSystem::level == 1) {
		// first floor ceiling
		for (float x = startX; x <= 1200 / 30.0f * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 21.5 });
		}

		// first floor wall
		for (float y = ENV_BLOCK_WIDTH_PX * 21.5; y >= 10 * ENV_BLOCK_WIDTH_PX;
			y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 39.5, y });
		}
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 48.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 21.5 });
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 45.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 25.5 });
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 44.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 19.5 });
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 40.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 17.5 });
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 43.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 13.5 });

		// third floor floor
		for (float x = 34.5 * ENV_BLOCK_WIDTH_PX; x <= 1500 / 30.0f * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 6.5 });
		}

		for (float x = 10.5 * ENV_BLOCK_WIDTH_PX; x <= 20 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 6.5 });
		}

		// third floor wall
		for (float y = ENV_BLOCK_WIDTH_PX * 6.5; y >= 0 * ENV_BLOCK_WIDTH_PX;
			y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ 10.5 * ENV_BLOCK_WIDTH_PX, y });
		}

		for (float y = ENV_BLOCK_WIDTH_PX * 12.5; y >= 3 * ENV_BLOCK_WIDTH_PX;
			y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ 7.5 * ENV_BLOCK_WIDTH_PX, y });
		}
		// second floor wall
		for (float y = ENV_BLOCK_WIDTH_PX * 16.5; y >= 6 * ENV_BLOCK_WIDTH_PX;
			y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 36.5, y });
		}
		// seconf floor ceiling
		for (float x = 9.5 * ENV_BLOCK_WIDTH_PX; x <= 36 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 16.5 });
		}

		// third floor jumps
		for (float x = 11.5 * ENV_BLOCK_WIDTH_PX; x <= 20 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 13.5 });
		}

		for (float x = 20.5 * ENV_BLOCK_WIDTH_PX; x <= 24 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 10.5 });
		}

		for (float x = 24.5 * ENV_BLOCK_WIDTH_PX; x <= 30 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 4.5 });
		}
		// second floor jumps
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 7.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 17.5 });
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 3.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 13.5 });
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 1.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 10.5 });
		env_positions.push_back({ 4.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 8.5 });
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 6.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 5.5 });
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	}
	const float MAX_VELOCITY = 75.0f;
	for (uint i = 0; i < motion_registry.size(); i++) {
		Motion& motion = motion_registry.components[i];

		// Update position based on velocity for all entities (including the player)
		// motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
		// motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;

		Entity currentEntity = motion_registry.entities[i];
		if (registry.enemies.has(currentEntity)) {
			if (!WorldSystem::tutorial) {
				motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
				motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
			}
		} else if (registry.players.has(currentEntity)) {
			if (WorldSystem::tutorial) {
				motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
				motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
				if (motion.position.x > 300) {
					motion.position.x = 300;
				}
			} else {
				motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
				motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
			}
		} else {
			motion.position.x += motion.velocity.x * elapsed_ms / 1000.0f;
			motion.position.y += motion.velocity.y * elapsed_ms / 1000.0f;
		}

		// For players, apply gravity if the jump timer has expired
		if (registry.players.has(currentEntity)) {
			Player& player = registry.players.get(currentEntity);
			if (player.jump_timer <= 0) {
				motion.velocity.y += GRAVITY_ACCELERATION * elapsed_ms / 1000.f;
			} else {
				motion.velocity.y -= JUMP_ACCELERATION * elapsed_ms / 1000.f;
				player.jump_timer -= elapsed_ms / 1000.f;
			}
		}

		if (!WorldSystem::tutorial) {
			if (registry.enemies.has(currentEntity)) {
				Enemy& enemy = registry.enemies.get(currentEntity);
				// For normal enemies that have tracking (and are not bosses), skip gravity.
				if (enemy.has_tracking && !enemy.is_boss) {
					continue;
				}

				// add gravity to boss enemies
				// TODO: fix but where tracking overrides this gravity
				motion.velocity.y += GRAVITY_ACCELERATION * elapsed_ms / 1000.f;

				// Existing movement bounds handling:
				if (std::abs(motion.position.x - motion.init_position.x) > motion.travel_dist.x) {
					motion.velocity.x = -motion.velocity.x * getRandomMultiplier();
					motion.velocity.x = std::copysign(
						std::fmin(std::abs(motion.velocity.x), MAX_VELOCITY), motion.velocity.x);
				}
				if (std::abs(motion.position.y - motion.init_position.y) > motion.travel_dist.y) {
					motion.velocity.y = -motion.velocity.y * getRandomMultiplier();
					motion.velocity.y = std::copysign(
						std::fmin(std::abs(motion.velocity.y), MAX_VELOCITY), motion.velocity.y);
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
	}

	ComponentContainer<Motion>& motion_container = registry.motions;
	for (uint i = 0; i < motion_container.components.size(); i++) {
		Motion& motion_i = motion_container.components[i];
		Entity entity_i = motion_container.entities[i];

		for (uint j = 0; j < env_positions.size(); j++) {
			vec2 env_position = env_positions[j];
			vec2 env_size = env_sizes[j];
			vec2 overlap = aabbCollidesWithBlock(motion_i, env_position, env_size);
			if (overlap.x > 0 && overlap.y > 0) {
				if (registry.players.has(entity_i)) {
					Player player = registry.players.get(entity_i);
					if (overlap.x < overlap.y) {
						if (motion_i.velocity.x > 0) {
							motion_i.position.x -= overlap.x;
						} else {
							motion_i.position.x += overlap.x;
						}
						motion_i.velocity.x = 0;
					} else {
						if (motion_i.velocity.y > 0) {
							// std::cout << "Before assignment - Jump Timer: " << player.jump_timer
							// 		  << ", On Ground: " << player.on_ground << std::endl;

							// std::cout << "hit floor" << std::endl;
							motion_i.position.y -= overlap.y;
							motion_i.velocity.y = 0;

							player.on_ground = true;
							player.jump_timer = 10.f;
							// std::cout << "After assignment - Jump Timer: " << player.jump_timer
							// 		  << ", On Ground: " << player.on_ground << std::endl;
						} else {
							motion_i.position.y += overlap.y;
							player.on_ground = true;
							player.jump_timer = 0.f;
							motion_i.velocity.y = 0;
						}
					}
				} else if (registry.enemies.has(entity_i)) {
					Enemy enemies = registry.enemies.get(entity_i);
					if (overlap.x < overlap.y) {
						if (motion_i.position.x < env_position[0]) {
							motion_i.position.x -= overlap.x;
						} else {
							motion_i.position.x += overlap.x;
						}
						motion_i.velocity.x = 0;
					} else {
						if (motion_i.position.y < env_position[1]) {
							motion_i.position.y -= overlap.y;
						} else {
							motion_i.position.y += overlap.y;
						}
						motion_i.velocity.y = 0;
					}
				} else if (registry.projectiles.has(entity_i)) {
					registry.remove_all_components_of(entity_i);
				}
			}
		}
		for (uint j = i + 1; j < motion_container.components.size(); j++) {
			Motion& motion_j = motion_container.components[j];
			Entity entity_j = motion_container.entities[j];

			// Mesh-collision detection
			if (registry.bosses.has(entity_i)) {
				if (meshSpriteCollides(*registry.meshPtrs.get(entity_i), motion_i, motion_j)) {
					registry.collisions.emplace_with_duplicates(entity_i, entity_j);
				}
			} else if (registry.bosses.has(entity_j)) {
				if (meshSpriteCollides(*registry.meshPtrs.get(entity_j), motion_j, motion_i)) {
					registry.collisions.emplace_with_duplicates(entity_i, entity_j);
				}
			} else // aabb collision detection
			{
				vec2 overlap = aabbCollides(motion_i, motion_j);
				if (overlap.x > 0 && overlap.y > 0) {
					Entity entity_j = motion_container.entities[j];

					// Add collision event
					registry.collisions.emplace_with_duplicates(entity_i, entity_j);
				}
			}

			// IDK WHO WROTE THIS BUT DELETE UNNECESSARY CODE PLZ!!!
			// -------------------------------------------------------------------------------------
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
	ComponentContainer<Collision>& collision_container = registry.collisions;

	for (uint i = 0; i < collision_container.components.size(); i++) {
		Entity entityA = collision_container.entities[i];
		Entity entityB = collision_container.components[i].other;

		bool A_isPlayer = registry.players.has(entityA);
		bool A_isEnv = registry.environments.has(entityA);
		bool B_isPlayer = registry.players.has(entityB);
		bool B_isEnv = registry.environments.has(entityB);
		bool A_isEnemy = registry.enemies.has(entityA);
		bool B_isEnemy = registry.enemies.has(entityB);
		bool A_isStar = registry.starObstacles.has(entityA);
		bool B_isStar = registry.starObstacles.has(entityB);

		if ((A_isPlayer && B_isStar) || (B_isPlayer && A_isStar)) { }

		if ((A_isPlayer && B_isEnv) || (B_isPlayer && A_isEnv)) {
			Entity playerEntity, envEntity;
			if (A_isPlayer) {
				playerEntity = entityA;
				envEntity = entityB;
			} else {
				playerEntity = entityB;
				envEntity = entityA;
			}

			Motion& playerMotion = registry.motions.get(playerEntity);
			Motion& envMotion = registry.motions.get(envEntity);

			vec2 overlap = aabbCollides(playerMotion, envMotion);
			if (overlap.x > 0 && overlap.y > 0) {
				if (overlap.x < overlap.y) {
					if (playerMotion.position.x < envMotion.position.x) {
						playerMotion.position.x -= overlap.x;
					} else {
						playerMotion.position.x += overlap.x;
					}
					playerMotion.velocity.x = 0;
				} else {
					if (playerMotion.position.y < envMotion.position.y) {
						playerMotion.position.y -= overlap.y;
						playerMotion.velocity.y = 0;

						// registry.players.get(playerEntity).on_ground = true;
						// registry.players.get(playerEntity).jump_timer = 0.f;
					} else {
						playerMotion.position.y += overlap.y;
						playerMotion.velocity.y = 0;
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
			Motion& enemyMotion = registry.motions.get(enemyEntity);
			Motion& envMotion = registry.motions.get(envEntity);

			vec2 overlap = aabbCollides(enemyMotion, envMotion);
			if (overlap.x > 0 && overlap.y > 0) {
				if (overlap.x < overlap.y) {
					if (enemyMotion.position.x < envMotion.position.x) {
						enemyMotion.position.x -= overlap.x;
					} else {
						enemyMotion.position.x += overlap.x;
					}
					enemyMotion.velocity.x = 0;
				} else {
					if (enemyMotion.position.y < envMotion.position.y) {
						enemyMotion.position.y -= overlap.y;
					} else {
						enemyMotion.position.y += overlap.y;
					}
					enemyMotion.velocity.y = 0;
				}
			}
		}
	}
}

// Helper function to compute the cross product of two 2D vectors
float PhysicsSystem::cross(const vec2& a, const vec2& b) { return a.x * b.y - a.y * b.x; }

// Helper function to project a triangle onto an axis
void PhysicsSystem::projectTriangle(
	const std::array<vec2, 3>& triangle, const vec2& axis, float& min, float& max)
{
	min = std::numeric_limits<float>::max();
	max = std::numeric_limits<float>::lowest();

	for (const auto& vertex : triangle) {
		float projection = vertex.x * axis.x + vertex.y * axis.y; // Dot product
		min = std::min(min, projection);
		max = std::max(max, projection);
	}
}

// Helper function to project an AABB onto an axis
void PhysicsSystem::projectAABB(
	const vec2& aabbMin, const vec2& aabbMax, const vec2& axis, float& min, float& max)
{
	std::array<vec2, 4> corners = { vec2 { aabbMin.x, aabbMin.y }, vec2 { aabbMax.x, aabbMin.y },
		vec2 { aabbMin.x, aabbMax.y }, vec2 { aabbMax.x, aabbMax.y } };

	min = std::numeric_limits<float>::max();
	max = std::numeric_limits<float>::lowest();

	for (const auto& corner : corners) {
		float projection = corner.x * axis.x + corner.y * axis.y; // Dot product
		min = std::min(min, projection);
		max = std::max(max, projection);
	}
}

// Helper function to check if two projections overlap
bool PhysicsSystem::overlap(float min1, float max1, float min2, float max2)
{
	return !(max1 < min2 || max2 < min1);
}

// Function to check if a triangle intersects an AABB using the Separating Axis Theorem (SAT)
bool PhysicsSystem::triangleAABBIntersects(
	const std::array<vec2, 3>& triangle, const vec2& aabbMin, const vec2& aabbMax)
{
	std::array<vec2, 3> edges
		= { vec2 { triangle[1].x - triangle[0].x, triangle[1].y - triangle[0].y },
			  vec2 { triangle[2].x - triangle[1].x, triangle[2].y - triangle[1].y },
			  vec2 { triangle[0].x - triangle[2].x, triangle[0].y - triangle[2].y } };

	for (const auto& edge : edges) {
		vec2 axis = { -edge.y, edge.x };
		float minTri, maxTri, minAABB, maxAABB;
		projectTriangle(triangle, axis, minTri, maxTri);
		projectAABB(aabbMin, aabbMax, axis, minAABB, maxAABB);

		if (!overlap(minTri, maxTri, minAABB, maxAABB)) {
			return false;
		}
	}

	vec2 axes[] = { vec2 { 1, 0 }, vec2 { 0, 1 } };
	for (const auto& axis : axes) {
		float minTri, maxTri, minAABB, maxAABB;
		projectTriangle(triangle, axis, minTri, maxTri);
		projectAABB(aabbMin, aabbMax, axis, minAABB, maxAABB);

		if (!overlap(minTri, maxTri, minAABB, maxAABB)) {
			return false;
		}
	}

	return true;
}

// Helper function to transform a vertex from local space to world space
vec2 PhysicsSystem::transformVertex(const vec2& vertex, const Motion& motion)
{
	float cosA = cos(motion.angle);
	float sinA = sin(motion.angle);
	vec2 rotated = { vertex.x * cosA - vertex.y * sinA, vertex.x * sinA + vertex.y * cosA };
	return rotated * motion.scale + motion.position;
}
// Function to check if a mesh intersects a sprite
bool PhysicsSystem::meshSpriteCollides(
	const Mesh& mesh, const Motion& meshMotion, const Motion& spriteMotion)
{
	vec2 spriteMin = { spriteMotion.position.x - spriteMotion.scale.x / 2,
		spriteMotion.position.y - spriteMotion.scale.y / 2 };
	vec2 spriteMax = { spriteMotion.position.x + spriteMotion.scale.x / 2,
		spriteMotion.position.y + spriteMotion.scale.y / 2 };

	for (size_t i = 0; i < mesh.vertex_indices.size(); i += 3) {
		std::array<vec2, 3> triangle
			= { transformVertex(mesh.vertices[mesh.vertex_indices[i]].position, meshMotion),
				  transformVertex(mesh.vertices[mesh.vertex_indices[i + 1]].position, meshMotion),
				  transformVertex(mesh.vertices[mesh.vertex_indices[i + 2]].position, meshMotion) };

		if (triangleAABBIntersects(triangle, spriteMin, spriteMax)) {
			return true;
		}
	}

	return false;
}