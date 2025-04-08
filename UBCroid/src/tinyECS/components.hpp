#pragma once
#include "../ext/stb_image/stb_image.h"
#include "common.hpp"
#include <string>
#include <unordered_map>
#include <vector>

// Had to be defined above Item Struct
enum class ITEM_EFFECT {
	STRENGTH = 0,
	AGILITY = 1,
	INVISIBILITY = 2,
	HEALTH = 3,
	NONE = 4,
	KEY = 5
};

// Player component(blue invader)
struct Player {
	float health;
	int gender; // 0: Male 1:Female
	int weapon; // 0: Melees 1: Range
	bool on_ground;
	float jump_timer;
	float invincibility_timer = 0.f; // for collision
	bool visible;
	int ammo = 5; // number of bullets before needing to reload
	int attackDamage = 10;
	float item_timer = 0.f;
	float curr_speed = PLAYER_VELOCITY;
	ITEM_EFFECT curr_effect = ITEM_EFFECT::NONE;
	int reloadCooldown = 3.0f; // time until player can reload
};

enum class ENEMY_TYPE { Ranged = 0, Melee = 1, None = 2 };
enum class EnemyState { Idle, Chasing, Attacking, Retreating };
// Tower
struct Enemy {
	float range; // for vision / detection
	int timer_ms; // when to shoot - this could also be a separate timer
				  // component...
	float health;
	float shoot_timer = 0.0f;
	bool has_tracking;
	std::string biome;
	ENEMY_TYPE type;
	EnemyState state;

	bool is_boss;
	float lastPathUpdate = -1000.f;
	std::vector<ivec2> cachedPath;
};

// Item
struct Item {
	float y_pos;
	float loop_duration_sec;
	ITEM_EFFECT effect;
};

// Projectile
struct Projectile {
	int damage;
	int shotBy; // 0: Player 1: Enemy 2: Dog Boss

	bool has_tracking;
};

// used for Entities that cause damage
struct Deadly // Enemy, Projectile
{ };

// used for edible entities
struct Eatable // Item
{ };

// used for edible entities
struct Playable // Player
{ };

// All data relevant to the shape and motion of entities
struct Motion {
	vec2 position = { 0, 0 };
	vec2 init_position = { 0, 0 };
	float angle = 0;
	vec2 velocity = { 0, 0 };
	vec2 travel_dist = { 0, 0 };
	vec2 scale = { 10, 10 };
	vec2 grid_pos = { 0, 0 };
};

// Stucture to store collision information
struct Collision {
	// Note, the first object is stored in the ECS container.entities
	Entity other; // the second object involved in the collision
	Collision(Entity& other) { this->other = other; };
};

// Data structure for toggling debug mode
struct Debug {
	bool in_debug_mode = 0;
	bool in_freeze_mode = 0;
};
extern Debug debugging;

// Sets the brightness of the screen
struct ScreenState {
	float darken_screen_factor = -1;
	bool showGameClear = false;
};

// A struct to refer to debugging graphics in the ECS
struct DebugComponent {
	// Note, an empty struct has size 1
};

// Single Vertex Buffer element for non-textured meshes (coloured.vs.glsl &
// chicken.vs.glsl)
struct ColoredVertex {
	vec3 position;
	vec3 color;
};

// Single Vertex Buffer element for textured sprites (textured.vs.glsl)
struct TexturedVertex {
	vec3 position;
	vec2 texcoord;
};

// Mesh datastructure for storing vertex and index buffers
struct Mesh {
	static bool loadFromOBJFile(std::string obj_path, std::vector<ColoredVertex>& out_vertices,
		std::vector<uint16_t>& out_vertex_indices, vec2& out_size);
	vec2 original_size = { 1, 1 };
	std::vector<ColoredVertex> vertices;
	std::vector<uint16_t> vertex_indices;
};

struct Environment { };

struct GoalDoor { };

/**
 * The following enumerators represent global identifiers refering to graphic
 * assets. For example TEXTURE_ASSET_ID are the identifiers of each texture
 * currently supported by the system.
 *
 * So, instead of referring to a game asset directly, the game logic just
 * uses these enumerators and the RenderRequest struct to inform the renderer
 * how to structure the next draw command.
 *
 * There are 2 reasons for this:
 *
 * First, game assets such as textures and meshes are large and should not be
 * copied around as this wastes memory and runtime. Thus separating the data
 * from its representation makes the system faster.
 *
 * Second, it is good practice to decouple the game logic from the render logic.
 * Imagine, for example, changing from OpenGL to Vulkan, if the game logic
 * depends on OpenGL semantics it will be much harder to do the switch than if
 * the renderer encapsulates all asset data and the game logic is agnostic to
 * it.
 *
 * The final value in each enumeration is both a way to keep track of how many
 * enums there are, and as a default value to represent uninitialized fields.
 */

enum class TEXTURE_ASSET_ID {
	PLAYER_RUN_1 = 0,
	PLAYER_RUN_2 = PLAYER_RUN_1 + 1,
	PLAYER_RUN_3 = PLAYER_RUN_2 + 1,
	PLAYER_RUN_4 = PLAYER_RUN_3 + 1,
	PLAYER_RUN_5 = PLAYER_RUN_4 + 1,
	PLAYER_RUN_6 = PLAYER_RUN_5 + 1,
	PLAYER_RUN_7 = PLAYER_RUN_6 + 1,
	Enemy = PLAYER_RUN_7 + 1, // Im using normal texture as ranged enemy
	Enemy2 = Enemy + 1, // Im using ice texture as melee enemy
	TOWER = Enemy2 + 1,
	PROJECTILE = TOWER + 1,
	GROUND = PROJECTILE + 1,
	TRIANGLE = GROUND + 1,
	Wall = TRIANGLE + 1,
	CYBERPUNK_DOOR = Wall + 1,
	PLAYER_SHOOT = CYBERPUNK_DOOR + 1,
	PLAYER_IDLE_1 = PLAYER_SHOOT + 1,
	PLAYER_IDLE_2 = PLAYER_IDLE_1 + 1,
	PLAYER_IDLE_3 = PLAYER_IDLE_2 + 1,
	PLAYER_JUMP_1 = PLAYER_IDLE_3 + 1,
	PLAYER_JUMP_2 = PLAYER_JUMP_1 + 1,
	PLAYER_JUMP_3 = PLAYER_JUMP_2 + 1,
	BACKGROUND = PLAYER_JUMP_3 + 1,
	TEXTBOX1 = BACKGROUND + 1,
	TEXTBOX2 = TEXTBOX1 + 1,
	TEXTBOX3 = TEXTBOX2 + 1,
	TEXTBOX4 = TEXTBOX3 + 1,
	TEXTBOX5 = TEXTBOX4 + 1,
	TEXTBOX6 = TEXTBOX5 + 1,
	DOG_WALK_1 = TEXTBOX6 + 1,
	DOG_WALK_2 = DOG_WALK_1 + 1,
	DOG_WALK_3 = DOG_WALK_2 + 1,
	DOG_WALK_4 = DOG_WALK_3 + 1,
	DOG_WALK_5 = DOG_WALK_4 + 1,
	DOG_WALK_6 = DOG_WALK_5 + 1,
	DOG_WALK_7 = DOG_WALK_6 + 1,
	DOG_WALK_8 = DOG_WALK_7 + 1,
	DOG_WALK_9 = DOG_WALK_8 + 1,
	DOG_WALK_10 = DOG_WALK_9 + 1,
	DOG_WALK_11 = DOG_WALK_10 + 1,
	DOG_WALK_12 = DOG_WALK_11 + 1,
	DOG_PROJECTILE = DOG_WALK_12 + 1,
	DOG_SHOOT_1 = DOG_PROJECTILE + 1,
	DOG_SHOOT_2 = DOG_SHOOT_1 + 1,
	DOG_SHOOT_3 = DOG_SHOOT_2 + 1,
	DOG_SHOOT_4 = DOG_SHOOT_3 + 1,
	DOG_SHOOT_5 = DOG_SHOOT_4 + 1,
	DOG_SHOOT_6 = DOG_SHOOT_5 + 1,
	DOG_SHOOT_7 = DOG_SHOOT_6 + 1,
	DOG_SHOOT_8 = DOG_SHOOT_7 + 1,
	DOG_SHOOT_9 = DOG_SHOOT_8 + 1,
	RELOAD_TEXT = DOG_SHOOT_9 + 1,
	LEVEL_ONE_MAP = RELOAD_TEXT + 1,
	CYBERPUNK_BG1 = LEVEL_ONE_MAP + 1,
	CYBERPUNK_BG2 = CYBERPUNK_BG1 + 1,
	UNDERWATER_BG = CYBERPUNK_BG2 + 1,
	CYBERPUNK_BG3 = UNDERWATER_BG + 1,
	ITEM_POWER = CYBERPUNK_BG3 + 1,
	LEVEL_FOUR_MAP = ITEM_POWER + 1,
	BUBBLE = LEVEL_FOUR_MAP + 1,
	HEALTH_PACK = BUBBLE + 1,
	BUFF_STRENGTH = HEALTH_PACK + 1,
	BUFF_AGILITY = BUFF_STRENGTH + 1,
	BUFF_INVISIBILITY = BUFF_AGILITY + 1,

	DESERT_BG = BUFF_INVISIBILITY + 1,
	FIRE_RED = DESERT_BG + 1,
	FIRE_BLACK = FIRE_RED + 1,
	DESERT_WALL = FIRE_BLACK + 1,
	WATER_WALL = DESERT_WALL + 1,
	BIOMES = WATER_WALL + 1,
	CYBERPUNK = BIOMES + 1,
	OCEAN = CYBERPUNK + 1,
	DESERT = OCEAN + 1,
	KEY = DESERT + 1,
	ALL_KEYS = KEY + 1,
	STILL_ENEMY = ALL_KEYS + 1,

	LEVEL_TWO_MAP = STILL_ENEMY + 1,
	LEVEL_THREE_MAP = LEVEL_TWO_MAP + 1,
	LEVEL_DESERT_MAP = LEVEL_THREE_MAP + 1,
	LEVEL_UNDERWATER_MAP = LEVEL_DESERT_MAP + 1,
	BUFF = LEVEL_UNDERWATER_MAP + 1,
	KEYS = BUFF + 1,
	MELEE = KEYS + 1,
	GHOST = MELEE + 1,

	MALE_RUN_1 = GHOST + 1,
	MALE_RUN_2 = MALE_RUN_1 + 1,
	MALE_RUN_3 = MALE_RUN_2 + 1,
	MALE_RUN_4 = MALE_RUN_3 + 1,
	MALE_RUN_5 = MALE_RUN_4 + 1,
	MALE_RUN_6 = MALE_RUN_5 + 1,
	MALE_RUN_7 = MALE_RUN_6 + 1,
	MALE_IDLE_1 = MALE_RUN_7 + 1,
	MALE_IDLE_2 = MALE_IDLE_1 + 1,
	MALE_IDLE_3 = MALE_IDLE_2 + 1,
	MALE_JUMP_1 = MALE_IDLE_3 + 1,
	MALE_JUMP_2 = MALE_JUMP_1 + 1,
	MALE_JUMP_3 = MALE_JUMP_2 + 1,
	MALE_SHOOT = MALE_JUMP_3 + 1,

	LEVEL_SIX_MAP = MALE_SHOOT + 1,
	LEVEL_SEVEN_MAP = LEVEL_SIX_MAP + 1,
	LEVEL_EIGHT_MAP = LEVEL_SEVEN_MAP + 1,
	LEVEL_NINE_MAP = LEVEL_EIGHT_MAP + 1,
	LEVEL_TEN_MAP = LEVEL_NINE_MAP + 1,
	LEVEL_ELEVEN_MAP = LEVEL_TEN_MAP + 1,
	SAVE = LEVEL_ELEVEN_MAP + 1,
	TUTORIAL_ENEMY = SAVE + 1,
	BUBBLE_ANIM1 = 	TUTORIAL_ENEMY + 1,
	BUBBLE_ANIM2 = BUBBLE_ANIM1 + 1,
	BUBBLE_ANIM3 = BUBBLE_ANIM2 + 1,
	LOSE = BUBBLE_ANIM3 + 1,
	WIN = LOSE + 1,
	TEXTURE_COUNT
};
const int texture_count = (int)TEXTURE_ASSET_ID::TEXTURE_COUNT;

enum class EFFECT_ASSET_ID {
	COLOURED = 0,
	EGG = COLOURED + 1,
	CHICKEN = EGG + 1,
	TEXTURED = CHICKEN + 1,
	VIGNETTE = TEXTURED + 1,
	ENV = VIGNETTE + 1,
	EFFECT_COUNT = ENV + 1
};
const int effect_count = (int)EFFECT_ASSET_ID::EFFECT_COUNT;

enum class GEOMETRY_BUFFER_ID {
	CHICKEN = 0,
	SPRITE = CHICKEN + 1,
	TRIANGLE = SPRITE + 1,
	EGG = TRIANGLE + 1,
	DEBUG_LINE = EGG + 1,
	SCREEN_TRIANGLE = DEBUG_LINE + 1,
	GEOMETRY_COUNT = SCREEN_TRIANGLE + 1
};
const int geometry_count = (int)GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;

struct RenderRequest {
	TEXTURE_ASSET_ID used_texture = TEXTURE_ASSET_ID::TEXTURE_COUNT;
	EFFECT_ASSET_ID used_effect = EFFECT_ASSET_ID::EFFECT_COUNT;
	GEOMETRY_BUFFER_ID used_geometry = GEOMETRY_BUFFER_ID::GEOMETRY_COUNT;
};

struct Animation {
	float acc = 0.0f; // time acc in ms
	int frame = 0;
	TEXTURE_ASSET_ID type = TEXTURE_ASSET_ID::PLAYER_RUN_1;
};

struct TextBox {
	vec2 pos = { 0, 0 };
};

// A2: simple A-star node
struct Node {
	uint G, H, F;
	ivec2 position;
	ivec2 parent;

	// Default constructor
	Node()
		: G(0)
		, H(0)
		, F(0)
		, position(ivec2(-1, -1))
		, parent(ivec2(-1, -1))
	{
	}

	Node(ivec2 position_, ivec2 parent_, uint g_, uint h_)
		: G(g_)
		, H(h_)
		, position(position_)
		, parent(parent_)
	{
		F = G + H;
	}

	uint get_score() const { return G + H; }

	bool operator==(const Node& rhs) const { return this->position == rhs.position; }
	bool operator==(const ivec2& pos) const { return this->position == pos; }
};

// used for the health bar
// gives the healthbar position and color
// color is important because boss and player and different healthbar color
// and the background is gray which is a seperate thing to render
struct UIVertex {
	vec3 position;
	vec3 color;
};

struct Boss { };

struct Bubble {
	// initial depth the bubble spawned from
	float waterDepth;
	// amount of time it has been alive
	float lifetime;

	bool exploded = false;
	float animTimer = 0.0f;
	int animFrame = 0;
};

struct Background { };

struct Win { };

struct Lose {};

struct Character {
	unsigned int TextureID;
	glm::ivec2 Size;
	glm::ivec2 Bearing;
	unsigned int Advance;
	char character;
};