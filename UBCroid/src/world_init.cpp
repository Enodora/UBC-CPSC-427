#include "world_init.hpp"
#include "tinyECS/registry.hpp"
#include <iostream>
#include <random>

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
Entity createEnemy(RenderSystem* renderer, vec2 position, vec2 velocity, vec2 travel_dist,
	bool has_tracking, ENEMY_TYPE type, const std::string& biome)
{
	// reserve an entity
	auto entity = Entity();

	// enemy
	Enemy& enemy = registry.enemies.emplace(entity);
	enemy.health = INVADER_HEALTH;
	enemy.has_tracking = has_tracking;
	enemy.type = type;
	enemy.biome = biome;
	enemy.lastPathUpdate = -1000.f;

	// store a reference to the potentially re-used mesh object
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// TODO A1: initialize the position, scale, and physics components
	auto& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = velocity;
	motion.position = position;
	motion.init_position = position;
	motion.travel_dist = travel_dist;

	// resize, set scale to negative if you want to make it face the opposite way
	// motion.scale = vec2({ -INVADER_BB_WIDTH, INVADER_BB_WIDTH });
	motion.scale = vec2({ INVADER_BB_WIDTH, INVADER_BB_HEIGHT });

	// Change appearance depending on ranged or melee type
	TEXTURE_ASSET_ID sprite;
	if (has_tracking == true) {
		sprite = TEXTURE_ASSET_ID::GHOST;
	} else if (type == ENEMY_TYPE::Ranged) {
		sprite = TEXTURE_ASSET_ID::Enemy;
	} else {
		sprite = TEXTURE_ASSET_ID::MELEE;
	}

	// create an (empty) Bug component to be able to refer to all bug
	registry.deadlyComponents.emplace(entity);
	registry.renderRequests.insert(
		entity, { sprite, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	return entity;
}

Entity createPlayer(RenderSystem* renderer, vec2 position, int player_health)
{
	auto entity = Entity();

	// new player
	Player& player = registry.players.emplace(entity);
	player.health = player_health;
	player.on_ground = false;
	player.jump_timer = 0.f;
	player.reloadCooldown = 3.0f;
	// player.gender = 0; // default to male (0: Male, 1: Female), we can make a function for this
					   // later once we make a character setting screen

	// Store a reference to the potentially re-used mesh object (the value is
	// stored in the resource cache)
	Mesh& mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	registry.meshPtrs.emplace(entity, &mesh);

	// Initialize the motion
	auto& motion = registry.motions.emplace(entity);
	motion.velocity = { 0.f, 0.f };
	motion.position = position;
	motion.scale = vec2({ INVADER_BB_WIDTH, INVADER_BB_HEIGHT });
	motion.angle = 0;

	// Initialize the animation
	auto& animation = registry.animations.emplace(entity);
	animation.frame = 0;
	animation.acc = 0.0f;

	// set the initial animation type based on gender
	animation.type
		= player.gender == 0 ? TEXTURE_ASSET_ID::MALE_RUN_1 : TEXTURE_ASSET_ID::PLAYER_RUN_1;

	// set the initial texture based on gender
	TEXTURE_ASSET_ID initialTexture
		= player.gender == 0 ? TEXTURE_ASSET_ID::MALE_RUN_1 : TEXTURE_ASSET_ID::PLAYER_RUN_1;
	registry.renderRequests.insert(
		entity, { initialTexture, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	return entity;
}

void removeTower(vec2 position)
{
	// remove any enemies at this position
	for (Entity& tower_entity : registry.enemies.entities) {
		// get each tower's position to determine it's row
		const Motion& tower_motion = registry.motions.get(tower_entity);

		if (tower_motion.position.y == position.y) {
			// remove this tower
			registry.remove_all_components_of(tower_entity);
			std::cout << "tower removed" << std::endl;
		}
	}
}

Entity createProjectile(
	vec2 pos, vec2 size, vec2 velocity, int shotBy, bool is_tracking, int damage)
{
	auto entity = Entity();

	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.scale = size;
	motion.velocity = velocity;
	motion.angle = 0.f;

	// New projectile texture for tracking projectile
	if (is_tracking) {
		registry.renderRequests.insert(entity,
			{ TEXTURE_ASSET_ID::DOG_PROJECTILE, EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::SPRITE });
	} else {
		registry.renderRequests.insert(entity,
			{ TEXTURE_ASSET_ID::PROJECTILE, EFFECT_ASSET_ID::TEXTURED,
				GEOMETRY_BUFFER_ID::SPRITE });
	}

	registry.projectiles.emplace(entity, Projectile { damage, shotBy, is_tracking });

	return entity;
}

Entity createItem(vec2 pos)
{
	auto entity = Entity();
	std::cout << "Created Item Entity ID: " << entity << std::endl;

	Motion& motion = registry.motions.emplace(entity);
	std::cout << "Entity Motion I: " << &motion << std::endl;
	motion.position = pos;
	motion.scale = { ITEM_BB_WIDTH, ITEM_BB_HEIGHT };
	motion.velocity = { 0.f, 0.f };
	motion.angle = 0.f;

	registry.renderRequests.insert(entity,
		{ TEXTURE_ASSET_ID::ITEM_POWER, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	Item& item = registry.items.emplace(entity);
	item.y_pos = pos.y;
	item.loop_duration_sec = 2.f;

	// Randomness for item effect
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<> distr(0, 2);
	int randomNum = distr(gen);
	item.effect = static_cast<ITEM_EFFECT>(randomNum);

	return entity;
}

Entity createLine(vec2 position, vec2 scale)
{
	Entity entity = Entity();

	// Store a reference to the potentially re-used mesh object (the value is
	// stored in the resource cache)
	registry.renderRequests.insert(entity,
		{ // usage TEXTURE_COUNT when no texture is needed, i.e., an .obj or other
		  // vertices are used instead
			TEXTURE_ASSET_ID::TEXTURE_COUNT, EFFECT_ASSET_ID::EGG,
			GEOMETRY_BUFFER_ID::DEBUG_LINE });

	// Create motion
	Motion& motion = registry.motions.emplace(entity);
	motion.angle = 0.f;
	motion.velocity = { 0, 0 };
	motion.position = position;
	motion.scale = scale;

	registry.debugComponents.emplace(entity);
	return entity;
}

// to generate static environmental objects as entities
Entity createEnvironment(vec2 pos, vec2 size)
{
	auto entity = Entity();
	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.scale = size;
	motion.velocity = vec2(0, 0);
	motion.angle = 0.f;

	registry.renderRequests.insert(entity,
		{ TEXTURE_ASSET_ID::GROUND, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });
	registry.environments.emplace(entity, Environment {});
	return entity;
}

Entity createText(RenderSystem* renderer, vec2 pos, TEXTURE_ASSET_ID textureID, vec2 size)
{
	auto entity = Entity();
	Motion& motion = registry.motions.emplace(entity);
	registry.textBox.emplace(entity);
	motion.position = pos;
	motion.scale = size;
	motion.velocity = vec2(0, 0);
	motion.angle = 0.f;

	registry.renderRequests.insert(
		entity, { textureID, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	return entity;
}

// for calculation of grid cell centers for environmental blocks
vec2 gridCellCenter(vec2 gridPos)
{
	float centerX = gridPos.x * ENV_BLOCK_WIDTH_PX + ENV_BLOCK_WIDTH_PX / 2.0f;
	float centerY = gridPos.y * ENV_BLOCK_HEIGHT_PX + ENV_BLOCK_HEIGHT_PX / 2.0f;
	return vec2(centerX, centerY);
}

// Helper: Given a world position (in pixels), compute its grid cell coordinate.
ivec2 gridCoordFromPosition(const vec2& pos)
{
	int cellX = static_cast<int>(std::floor(pos.x / ENV_BLOCK_WIDTH_PX));
	int cellY = static_cast<int>(std::floor(pos.y / ENV_BLOCK_HEIGHT_PX));
	return ivec2(cellX, cellY);
}

Entity createEnvironmentCell(vec2 gridPos, vec2 size)
{
	vec2 centerPos = gridCellCenter(gridPos);
	std::cout << "Placing block at: (" << gridPos.x << ", " << gridPos.y << ") with size: ("
			  << size.x << ", " << size.y << ")\n";

	vec2 cellSize = size;
	return createEnvironment(centerPos, cellSize);
}

Entity createGoalDoor(RenderSystem* renderer, vec2 position, vec2 size, float angle)
{
	auto entity = Entity();

	registry.goalDoors.emplace(entity);

	Motion& motion = registry.motions.emplace(entity);
	motion.position = position;
	motion.scale = size;
	motion.velocity = vec2(0, 0);
	motion.angle = angle;

	registry.renderRequests.insert(entity,
		{ TEXTURE_ASSET_ID::CYBERPUNK_DOOR, EFFECT_ASSET_ID::TEXTURED,
			GEOMETRY_BUFFER_ID::SPRITE });

	return entity;
}

Entity createBackground(RenderSystem* renderer, TEXTURE_ASSET_ID textureID)
{
	Entity entity = Entity();
	registry.background.emplace(entity);
	Motion& motion = registry.motions.emplace(entity);
	motion.position = vec2(WINDOW_WIDTH_PX / 2, WINDOW_HEIGHT_PX / 2);
	motion.scale = vec2(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX);
	motion.velocity = vec2(0, 0);
	motion.angle = 0.f;
	registry.renderRequests.insert(
		entity, { textureID, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	return entity;
}

Entity createWin(RenderSystem* renderer)
{
	Entity entity = Entity();
	registry.win.emplace(entity);
	Motion& motion = registry.motions.emplace(entity);
	motion.position = vec2(WINDOW_WIDTH_PX / 2, WINDOW_HEIGHT_PX / 2);
	motion.scale = vec2(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX);
	motion.velocity = vec2(0, 0);
	motion.angle = 0.f;
	registry.renderRequests.insert(
		entity, { TEXTURE_ASSET_ID::WIN , EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	return entity;
}

Entity createLose(RenderSystem* renderer)
{
	Entity entity = Entity();
	registry.lose.emplace(entity);
	Motion& motion = registry.motions.emplace(entity);
	motion.position = vec2(WINDOW_WIDTH_PX / 2, WINDOW_HEIGHT_PX / 2);
	motion.scale = vec2(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX);
	motion.velocity = vec2(0, 0);
	motion.angle = 0.f;
	registry.renderRequests.insert(
		entity, { TEXTURE_ASSET_ID::LOSE, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	return entity;
}

Entity createBoss(RenderSystem* renderer, vec2 position, vec2 vel, bool has_tracking)
{
	Entity entity = Entity();

	// create boss enemy
	Enemy& enemy = registry.enemies.emplace(entity);
	enemy.health = BOSS_HEALTH; // boss has 500 HP
	enemy.has_tracking = true; // boss always tracks the player
	enemy.is_boss = true; // mark this enemy as a boss
	enemy.biome = "cyberpunk";

	// Setup the motion component.
	Motion& motion = registry.motions.emplace(entity);
	motion.position = position;
	motion.velocity = { 40.f, 0.f };
	motion.init_position = position;

	motion.scale = vec2 { INVADER_BB_WIDTH * 6, INVADER_BB_HEIGHT * 6 };
	motion.angle = 0.f;

	registry.bosses.emplace(entity);

	// Attach the shared sprite mesh.
	Mesh& bossMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
	std::vector<ColoredVertex> vertices;
	std::vector<uint16_t> vertex_indices;
	vec2 mesh_size;

	// Assuming the OBJ file is located at "data/meshes/star.obj"
	if (Mesh::loadFromOBJFile(mesh_path("boss.obj"), vertices, vertex_indices, mesh_size)) {
		// Store the loaded mesh data in the starMesh object
		bossMesh.vertices = vertices;
		bossMesh.vertex_indices = vertex_indices;
		bossMesh.original_size = mesh_size;
	} else {
		// Handle the error case where the mesh could not be loaded
		std::cerr << "Failed to load mesh for star obstacle!" << std::endl;
		// You might want to return an invalid entity or handle this error differently
		return entity;
	}
	registry.meshPtrs.emplace(entity, &bossMesh);

	// Set the render request to use the boss texture
	registry.renderRequests.insert(entity,
		{ TEXTURE_ASSET_ID::DOG_WALK_1, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	// Add an animation component and start with the walking animation.
	Animation& anim = registry.animations.emplace(entity);
	anim.frame = 0;
	anim.acc = 0.0f;
	anim.type = TEXTURE_ASSET_ID::DOG_WALK_1;

	return entity;
}

Entity createEnvironmentTriangle(RenderSystem* renderer, vec2 pos, vec2 size)
{
	auto entity = Entity();

	Motion& motion = registry.motions.emplace(entity);
	motion.position = pos;
	motion.scale = size;
	motion.velocity = vec2(0.f, 0.f);
	motion.angle = 0.f;

	registry.environments.emplace(entity, Environment {});

	registry.renderRequests.insert(entity,
		{ TEXTURE_ASSET_ID::TRIANGLE, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::TRIANGLE });

	Mesh& triangleMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::TRIANGLE);
	registry.meshPtrs.emplace(entity, &triangleMesh);

	return entity;
}

Entity createEnvironmentTriangleCell(RenderSystem* renderer, vec2 gridPos, vec2 size)
{
	vec2 centerPos = gridCellCenter(gridPos);
	return createEnvironmentTriangle(renderer, centerPos, size);
}

Entity createBubble(RenderSystem* renderer, vec2 pos)
{
	Entity bubble = Entity();

	Bubble& bubbleComp = registry.bubbles.emplace(bubble);
	// initial water depth is the y position of the bubble
	// where the bubble was spawned
	bubbleComp.waterDepth = pos.y;
	bubbleComp.lifetime = 0.f;

	auto& motion = registry.motions.emplace(bubble);
	motion.position = pos;
	// bubbles will increase in size as they rise
	// thats why they start small
	motion.scale = vec2(5.f, 5.f);

	float baseVelocity = 50.f;
	// the initial velocity is affected by depth
	// lower in the game = higher pos.y = slower velocity
	float initialVelocity = baseVelocity * (1.f - std::min(pos.y / 500.f, 1.f));

	motion.velocity = vec2(0.f, -initialVelocity);
	motion.angle = 0.f;

	registry.renderRequests.insert(bubble,
		{ TEXTURE_ASSET_ID::BUBBLE, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	return bubble;
}

Entity createHealthPack(vec2 pos)
{
	Entity healthPack = Entity();

	auto& motion = registry.motions.emplace(healthPack);
	motion.position = pos;
	motion.scale = { ITEM_BB_WIDTH, ITEM_BB_HEIGHT };
	motion.velocity = vec2(0.f, 0.f);
	motion.angle = 0.f;

	auto& item = registry.items.emplace(healthPack);
	item.y_pos = pos.y;
	item.loop_duration_sec = 1.f;
	item.effect = ITEM_EFFECT::HEALTH;

	registry.renderRequests.insert(healthPack,
		{ TEXTURE_ASSET_ID::HEALTH_PACK, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	return healthPack;
}

Entity createKey(vec2 pos)
{
	Entity key = Entity();

	auto& motion = registry.motions.emplace(key);
	motion.position = pos;
	motion.scale = { ITEM_BB_WIDTH - 5, ITEM_BB_HEIGHT - 5 };
	motion.velocity = vec2(0.f, 0.f);
	motion.angle = 0.f;

	auto& item = registry.items.emplace(key);
	item.y_pos = pos.y;
	item.loop_duration_sec = 1.f;
	item.effect = ITEM_EFFECT::KEY;

	registry.renderRequests.insert(
		key, { TEXTURE_ASSET_ID::KEY, EFFECT_ASSET_ID::TEXTURED, GEOMETRY_BUFFER_ID::SPRITE });

	return key;
}