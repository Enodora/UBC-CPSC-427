#pragma once

#include "common.hpp"
#include "render_system.hpp"
#include "tinyECS/tiny_ecs.hpp"

// invaders
Entity createEnemy(RenderSystem* renderer, vec2 position, vec2 velocity, vec2 travel_dist,
	bool has_tracking, ENEMY_TYPE type, const std::string& biome = "cyberpunk");

// enemies
Entity createPlayer(RenderSystem* renderer, vec2 position, int player_health);

void removeTower(vec2 position);

// projectile
Entity createProjectile(
	vec2 pos, vec2 size, vec2 velocity, int shoyBy, bool is_tracking, int power);

Entity createItem(vec2 pos);

// grid lines to show tile positions
Entity createGridLine(vec2 start_pos, vec2 end_pos);

// debugging red lines
Entity createLine(vec2 position, vec2 size);

// legacy
// the player
Entity createChicken(RenderSystem* renderer, vec2 position);

Entity createEnvironmentCell(
	vec2 gridPos, vec2 size = vec2(ENV_BLOCK_WIDTH_PX, ENV_BLOCK_HEIGHT_PX));

vec2 gridCellCenter(vec2 gridPos);
ivec2 gridCoordFromPosition(const vec2& pos);
Entity createEnvironment(vec2 pos, vec2 size);

Entity createGoalDoor(RenderSystem* renderer, vec2 position, vec2 size, float angle= 0.f);

Entity createBackground(RenderSystem* renderer, TEXTURE_ASSET_ID textureID);

Entity createWin(RenderSystem* renderer);

Entity createLose(RenderSystem* renderer);

Entity createText(RenderSystem* renderer, vec2 pos, TEXTURE_ASSET_ID textureID, vec2 size);
Entity loadMiniMap(RenderSystem* renderer, vec2 pos, TEXTURE_ASSET_ID textureID, vec2 size);

Entity createBoss(RenderSystem* renderer, vec2 position, vec2 vel, bool has_tracking);

Entity createEnvironmentTriangle(RenderSystem* renderer, vec2 pos, vec2 size);
Entity createEnvironmentTriangleCell(RenderSystem* renderer, vec2 gridPos, vec2 size);

Entity createBubble(RenderSystem* renderer, vec2 pos);

Entity createHealthPack(vec2 pos);

Entity createKey(vec2 pos);