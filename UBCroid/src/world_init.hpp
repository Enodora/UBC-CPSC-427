#pragma once

#include "common.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include "render_system.hpp"

// invaders
Entity createEnemy(RenderSystem *renderer, vec2 position);

// enemies
Entity createPlayer(RenderSystem *renderer, vec2 position);

void removeTower(vec2 position);

// projectile
Entity createProjectile(vec2 pos, vec2 size, vec2 velocity);

// grid lines to show tile positions
Entity createGridLine(vec2 start_pos, vec2 end_pos);

// debugging red lines
Entity createLine(vec2 position, vec2 size);

// legacy
// the player
Entity createChicken(RenderSystem *renderer, vec2 position);

Entity createGroundCell(vec2 gridPos);

Entity createWallCell(vec2 gridPos);

vec2 gridCellCenter(vec2 gridPos);

Entity createGround(vec2 pos, vec2 size);

Entity createWall(vec2 pos, vec2 size);