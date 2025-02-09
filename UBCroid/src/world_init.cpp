#include "world_init.hpp"
#include "tinyECS/registry.hpp"
#include <iostream>

// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!! TODO A1: implement grid lines as gridLines with renderRequests and colors
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
Entity createGridLine(vec2 start_pos, vec2 end_pos)
{
	Entity entity = Entity();

	// TODO A1: create a gridLine component

	// re-use the "DEBUG_LINE" renderRequest
	/*
	registry.renderRequests.insert(
		entity,
		{
			TEXTURE_ASSET_ID::TEXTURE_COUNT,
			EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE
		}
	);
	*/

	// TODO A1: grid line color (choose your own color)

	return entity;
}

// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!! TODO A1: implement grid lines as gridLines with renderRequests and colors
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
Entity createEnemy(RenderSystem *renderer, vec2 position)
{
	// reserve an entity
	auto entity = Entity();

	// enemy
	Enemy &enemy = registry.enemies.emplace(entity);
	enemy.health = INVADER_HEALTH;

	// store a reference to the potentially re-used mesh object
	Mesh &mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// TODO A1: initialize the position, scale, and physics components
	auto &motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = {0, 0};
	motion.position = position;

	// resize, set scale to negative if you want to make it face the opposite way
	// motion.scale = vec2({ -INVADER_BB_WIDTH, INVADER_BB_WIDTH });
	motion.scale = vec2({INVADER_BB_WIDTH, INVADER_BB_HEIGHT});

	// create an (empty) Bug component to be able to refer to all bug
	registry.deadlyComponents.emplace(entity);
	registry.renderRequests.insert(
		entity,
		{TEXTURE_ASSET_ID::INVADER,
		 EFFECT_ASSET_ID::TEXTURED,
		 GEOMETRY_BUFFER_ID::SPRITE});

	return entity;
}

Entity createPlayer(RenderSystem *renderer, vec2 position)
{
	auto entity = Entity();

	// new player
	Player &player = registry.players.emplace(entity);
	player.on_ground = false;
	player.jump_timer = 0.f;

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	Mesh &mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// Initialize the motion
	auto &motion = registry.motions.emplace(entity);
	motion.velocity = {PLAYER_VELOCITY, GRAVITY};
	motion.position = position;
	motion.scale = vec2({INVADER_BB_WIDTH, INVADER_BB_HEIGHT});
	motion.angle = 0;

	registry.renderRequests.insert(
		entity,
		{TEXTURE_ASSET_ID::INVADER,
		 EFFECT_ASSET_ID::TEXTURED,
		 GEOMETRY_BUFFER_ID::SPRITE});

	return entity;
}

void removeTower(vec2 position)
{
	// remove any enemies at this position
	for (Entity &tower_entity : registry.enemies.entities)
	{
		// get each tower's position to determine it's row
		const Motion &tower_motion = registry.motions.get(tower_entity);

		if (tower_motion.position.y == position.y)
		{
			// remove this tower
			registry.remove_all_components_of(tower_entity);
			std::cout << "tower removed" << std::endl;
		}
	}
}

Entity createProjectile(vec2 pos, vec2 size, vec2 velocity)
{
	auto entity = Entity();

	Motion &motion = registry.motions.emplace(entity);
    motion.position = pos;
    motion.scale = size;
    motion.velocity = velocity;
    motion.angle = 0.f; 

    registry.renderRequests.insert(
        entity,
        {
            TEXTURE_ASSET_ID::PROJECTILE,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::SPRITE
		}
    );

	registry.projectiles.emplace(entity, Projectile{PROJECTILE_DAMAGE});

    return entity;
}

Entity createLine(vec2 position, vec2 scale)
{
	Entity entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is stored in the resource cache)
	registry.renderRequests.insert(
		entity,
		{// usage TEXTURE_COUNT when no texture is needed, i.e., an .obj or other vertices are used instead
		 TEXTURE_ASSET_ID::TEXTURE_COUNT,
		 EFFECT_ASSET_ID::EGG,
		 GEOMETRY_BUFFER_ID::DEBUG_LINE});

	// Create motion
	Motion &motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = {0, 0};
	motion.position = position;
	motion.scale = scale;

	registry.debugComponents.emplace(entity);
	return entity;
}

// to generate ground entities
Entity createGround(vec2 pos, vec2 size)
{
	auto entity = Entity();
	Motion &motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.scale = size;
	motion.velocity = vec2(0, 0);
	motion.angle = 0.f;

	registry.renderRequests.insert(
		entity,
		{TEXTURE_ASSET_ID::GROUND,
		 EFFECT_ASSET_ID::TEXTURED,
		 GEOMETRY_BUFFER_ID::SPRITE});
	registry.colors.emplace(entity, vec3(0.3f, 0.8f, 0.3f)); // green
	registry.grounds.emplace(entity, Ground{});
	return entity;
}

// to generate wall entities
Entity createWall(vec2 pos, vec2 size)
{
	auto entity = Entity();
	Motion &motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.scale = size;
	motion.velocity = vec2(0, 0);
	motion.angle = 0.f;

	registry.renderRequests.insert(
		entity,
		{TEXTURE_ASSET_ID::Wall,
		 EFFECT_ASSET_ID::TEXTURED,
		 GEOMETRY_BUFFER_ID::SPRITE});
	registry.colors.emplace(entity, vec3(0.5f, 0.5f, 0.5f)); // gray
	registry.walls.emplace(entity, Wall{});
	return entity;
}

// to calculate the center position of a cell from grid coordinates (tile coordinates)
vec2 gridCellCenter(vec2 gridPos)
{
	float centerX = gridPos.x * GRID_CELL_WIDTH_PX + GRID_CELL_WIDTH_PX / 2.0f;
	float centerY = gridPos.y * GRID_CELL_HEIGHT_PX + GRID_CELL_HEIGHT_PX / 2.0f;
	return vec2(centerX, centerY);
}

Entity createWallCell(vec2 gridPos)
{
	vec2 centerPos = gridCellCenter(gridPos);
	vec2 cellSize = vec2(GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX);
	return createWall(centerPos, cellSize);
}

Entity createGroundCell(vec2 gridPos)
{
	vec2 centerPos = gridCellCenter(gridPos);
	vec2 cellSize = vec2(GRID_CELL_WIDTH_PX, GRID_CELL_HEIGHT_PX);
	return createGround(centerPos, cellSize);
}