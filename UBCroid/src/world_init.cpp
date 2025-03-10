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
Entity createEnemy(RenderSystem *renderer, vec2 position, vec2 velocity,
                   vec2 travel_dist, bool has_tracking, ENEMY_TYPE type)
{
  // reserve an entity
  auto entity = Entity();

  // enemy
  Enemy &enemy = registry.enemies.emplace(entity);
  enemy.health = INVADER_HEALTH;
  enemy.has_tracking = has_tracking;
  enemy.type = type;

  // store a reference to the potentially re-used mesh object
  Mesh &mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
  registry.meshPtrs.emplace(entity, &mesh);

  // TODO A1: initialize the position, scale, and physics components
  auto &motion = registry.motions.emplace(entity);
  motion.angle = 0.f;
  motion.velocity = velocity;
  motion.position = position;
  motion.init_position = position;
  motion.travel_dist = travel_dist;

  // resize, set scale to negative if you want to make it face the opposite way
  // motion.scale = vec2({ -INVADER_BB_WIDTH, INVADER_BB_WIDTH });
  motion.scale = vec2({INVADER_BB_WIDTH, INVADER_BB_HEIGHT});

  // Change appearance depending on ranged or melee type
  TEXTURE_ASSET_ID sprite;
  if (type == ENEMY_TYPE::Ranged)
  {
    sprite = TEXTURE_ASSET_ID::Enemy;
  }
  else
  {
    sprite = TEXTURE_ASSET_ID::Enemy2;
  }

  // create an (empty) Bug component to be able to refer to all bug
  registry.deadlyComponents.emplace(entity);
  registry.renderRequests.insert(entity, {sprite,
                                          EFFECT_ASSET_ID::TEXTURED,
                                          GEOMETRY_BUFFER_ID::SPRITE});

  return entity;
}

Entity createPlayer(RenderSystem *renderer, vec2 position, int player_health)
{
  auto entity = Entity();

  // new player
  Player &player = registry.players.emplace(entity);
  player.health = player_health;
  player.on_ground = false;
  player.jump_timer = 0.f;

  // Store a reference to the potentially re-used mesh object (the value is
  // stored in the resource cache)
  Mesh &mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
  registry.meshPtrs.emplace(entity, &mesh);

  // Initialize the motion
  auto &motion = registry.motions.emplace(entity);
  motion.velocity = {0.f, 0.f};
  motion.position = position;
  motion.scale = vec2({INVADER_BB_WIDTH, INVADER_BB_HEIGHT});
  motion.angle = 0;

  // Initialize the animation
  auto &animation = registry.animations.emplace(entity);

  animation.frame = 0;
  animation.acc = 0.0f;
  // set the type of animation based on the invader type
  animation.type = TEXTURE_ASSET_ID::PLAYER_RUN_1;

  registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::PLAYER_RUN_1,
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

Entity createProjectile(vec2 pos, vec2 size, vec2 velocity, int shotBy, bool is_tracking)
{
  auto entity = Entity();

  Motion &motion = registry.motions.emplace(entity);
  motion.position = pos;
  motion.scale = size;
  motion.velocity = velocity;
  motion.angle = 0.f;

  // New projectile texture for tracking projectile
  if (is_tracking) {
    registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::DOG_PROJECTILE,
      EFFECT_ASSET_ID::TEXTURED,
      GEOMETRY_BUFFER_ID::SPRITE});
  } else {
    registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::PROJECTILE,
      EFFECT_ASSET_ID::TEXTURED,
      GEOMETRY_BUFFER_ID::SPRITE});
  }



  registry.projectiles.emplace(entity, Projectile{PROJECTILE_DAMAGE, shotBy, is_tracking});

  return entity;
}

Entity createItem(vec2 pos)
{
  auto entity = Entity();
  std::cout << "Created Item Entity ID: " << entity << std::endl;

  Motion &motion = registry.motions.emplace(entity);
  std::cout << "Entity Motion I: " << &motion << std::endl;
  motion.position = pos;
  motion.scale = {ITEM_BB_WIDTH, ITEM_BB_HEIGHT};
  motion.velocity = {0.f, 0.f};
  motion.angle = 0.f;

  registry.renderRequests.insert(
      entity,
      {TEXTURE_ASSET_ID::PROJECTILE,
       EFFECT_ASSET_ID::TEXTURED,
       GEOMETRY_BUFFER_ID::SPRITE});

  Item &item = registry.items.emplace(entity);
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
  registry.renderRequests.insert(
      entity,
      {// usage TEXTURE_COUNT when no texture is needed, i.e., an .obj or other
       // vertices are used instead
       TEXTURE_ASSET_ID::TEXTURE_COUNT, EFFECT_ASSET_ID::EGG,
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

// to generate static environmental objects as entities
Entity createEnvironment(vec2 pos, vec2 size)
{
  auto entity = Entity();
  Motion &motion = registry.motions.emplace(entity);
  motion.position = pos;
  motion.scale = size;
  motion.velocity = vec2(0, 0);
  motion.angle = 0.f;

  registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::GROUND,
                                          EFFECT_ASSET_ID::TEXTURED,
                                          GEOMETRY_BUFFER_ID::SPRITE});
  registry.environments.emplace(entity, Environment{});
  return entity;
}

Entity createText(RenderSystem *renderer, vec2 pos, TEXTURE_ASSET_ID textureID, vec2 size)
{
  auto entity = Entity();
  Motion &motion = registry.motions.emplace(entity);
  registry.textBox.emplace(entity);
  motion.position = pos;
  motion.scale = size;
  motion.velocity = vec2(0, 0);
  motion.angle = 0.f;

  registry.renderRequests.insert(entity, {textureID,
                                          EFFECT_ASSET_ID::TEXTURED,
                                          GEOMETRY_BUFFER_ID::SPRITE});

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
ivec2 gridCoordFromPosition(const vec2 &pos)
{
  int cellX = static_cast<int>(std::floor(pos.x / ENV_BLOCK_WIDTH_PX));
  int cellY = static_cast<int>(std::floor(pos.y / ENV_BLOCK_HEIGHT_PX));
  return ivec2(cellX, cellY);
}

Entity createEnvironmentCell(vec2 gridPos, vec2 size)
{
  vec2 centerPos = gridCellCenter(gridPos);
  std::cout << "Placing block at: (" << gridPos.x << ", " << gridPos.y << ") with size: (" << size.x << ", " << size.y << ")\n";

  vec2 cellSize = size;
  return createEnvironment(centerPos, cellSize);
}

Entity createHealthBar(float healthPercentage)
{
  vec2 barPos = vec2(0, 15);
  float barWidth = WINDOW_WIDTH_PX;
  vec2 barSize = vec2(barWidth * 2, 30.0f);

  auto entity = Entity();
  std::cout << "Created healtbar Entity ID: " << entity << std::endl;
  registry.healthBar.emplace(entity);
  Motion &motion = registry.motions.emplace(entity);
  std::cout << "Entity Motion m: " << &motion << std::endl;
  motion.position = barPos;
  motion.scale = barSize;

  auto entity_back = Entity();
  Motion &motion_back = registry.motions.emplace(entity_back);
  motion_back.position = barPos;
  motion_back.scale = barSize;
  registry.colors.emplace(entity, vec3(0.0f, 1.0f, 0.0f));
  std::cout << "Entity Back Motion: " << &motion_back << std::endl;
  std::cout << "Entity Motion: " << &motion << std::endl;

  // registry.renderRequests.insert(entity_back, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
  //                                              EFFECT_ASSET_ID::EGG,
  //                                              GEOMETRY_BUFFER_ID::SPRITE});
  registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::TEXTURE_COUNT,
                                          EFFECT_ASSET_ID::EGG,
                                          GEOMETRY_BUFFER_ID::DEBUG_LINE});
  return entity;
}

Entity createGoalDoor(RenderSystem *renderer, vec2 position, vec2 size)
{
  auto entity = Entity();

  registry.goalDoors.emplace(entity);

  Motion &motion = registry.motions.emplace(entity);
  motion.position = position;
  motion.scale = size;
  motion.velocity = vec2(0, 0);
  motion.angle = 0.f;

  registry.renderRequests.insert(entity, {TEXTURE_ASSET_ID::CYBERPUNK_DOOR,
                                          EFFECT_ASSET_ID::TEXTURED,
                                          GEOMETRY_BUFFER_ID::SPRITE});

  return entity;
}

Entity createBackground(RenderSystem *renderer)
{
  Entity entity = Entity();
  Motion &motion = registry.motions.emplace(entity);
  motion.position = vec2(WINDOW_WIDTH_PX / 2, WINDOW_HEIGHT_PX / 2);
  motion.scale = vec2(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX);
  motion.velocity = vec2(0, 0);
  motion.angle = 0.f;

  registry.renderRequests.insert(entity,
                                 {TEXTURE_ASSET_ID::BACKGROUND,
                                  EFFECT_ASSET_ID::TEXTURED,
                                  GEOMETRY_BUFFER_ID::SPRITE});

  return entity;
}

Entity createBoss(RenderSystem *renderer, vec2 position, vec2 vel, bool has_tracking) {
  Entity entity = Entity();
  
  // create boss enemy
  Enemy &enemy = registry.enemies.emplace(entity);
  enemy.health = 500;       // boss has 300 HP
  enemy.has_tracking = true; // boss always tracks the player
  enemy.is_boss = true;      // mark this enemy as a boss

  // Setup the motion component.
  Motion &motion = registry.motions.emplace(entity);
  motion.position = position;
  motion.velocity = {40.f, 0.f};
  motion.init_position = position;

  motion.scale = vec2{INVADER_BB_WIDTH * 6, INVADER_BB_HEIGHT * 6};
  motion.angle = 0.f;
  
  // Attach the shared sprite mesh.
  Mesh &mesh = renderer->getMesh(GEOMETRY_BUFFER_ID::SPRITE);
  registry.meshPtrs.emplace(entity, &mesh);
  
  // Set the render request to use the boss texture
  registry.renderRequests.insert(entity, {
      TEXTURE_ASSET_ID::DOG_WALK_1,
      EFFECT_ASSET_ID::TEXTURED,
      GEOMETRY_BUFFER_ID::SPRITE
  });
  
  // Add an animation component and start with the walking animation.
  Animation &anim = registry.animations.emplace(entity);
  anim.frame = 0;
  anim.acc = 0.0f;
  anim.type = TEXTURE_ASSET_ID::DOG_WALK_1;
  
  return entity;
}

Entity createEnvironmentTriangle(RenderSystem* renderer, vec2 pos, vec2 size)
{
    auto entity = Entity();

    Motion &motion = registry.motions.emplace(entity);
    motion.position = pos;
    motion.scale    = size;
    motion.velocity = vec2(0.f, 0.f);
    motion.angle    = 0.f;

    registry.environments.emplace(entity, Environment{});

    registry.renderRequests.insert(
        entity,
        {
            TEXTURE_ASSET_ID::TRIANGLE,
            EFFECT_ASSET_ID::TEXTURED,
            GEOMETRY_BUFFER_ID::TRIANGLE
        }
    );

    Mesh &triangleMesh = renderer->getMesh(GEOMETRY_BUFFER_ID::TRIANGLE);
    registry.meshPtrs.emplace(entity, &triangleMesh);

    return entity;
}

Entity createEnvironmentTriangleCell(RenderSystem* renderer, vec2 gridPos, vec2 size)
{
    vec2 centerPos = gridCellCenter(gridPos);
    return createEnvironmentTriangle(renderer, centerPos, size);
}
