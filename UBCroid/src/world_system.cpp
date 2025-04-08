// Header
// clang-format off
#include "world_system.hpp"
#include "SaveLoadSystem.hpp"
// clang-format on
#include "world_init.hpp"

// stlib
#include "physics_system.hpp"
#include <algorithm>
#include <cassert>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <random>
#include <sstream>
#include <string>

// create the world
// Reminder: turn on tutorial for submission
bool WorldSystem::tutorial = true;
int WorldSystem::level = 1;
std::string WorldSystem::biome = "desert";
std::vector<std::string> WorldSystem::biomes = { "ocean", "cyberpunk", "desert" };
vec2 WorldSystem::playerPosCyberpunk = PLAYER_STARTING_POS;
vec2 WorldSystem::playerPosOcean = PLAYER_STARTING_POS;
vec2 WorldSystem::playerPosDesert = PLAYER_STARTING_POS;
int WorldSystem::fire_count = 0;
bool WorldSystem::showIntroScreen = true;
bool WorldSystem::showCharacterSelectScreen = false;
bool WorldSystem::win = false;
bool WorldSystem::lose = false;

Entity extra_help_text;

WorldSystem::WorldSystem()
	: points(0)
	, max_towers(MAX_TOWERS_START)
	, next_invader_spawn(0)
	, invader_spawn_rate_ms(INVADER_SPAWN_RATE_MS)
	, levelIndex(2)
	// every 5 seconds spawn bubbles
	, spawnTimer(5.f)
	, keyCounter(0)
	, fireCountTimer(0.f)
	, fireDamageTimer(0.f)
	//  CODE for moving Camera
	// Uncomment when healthbar is fixed
	, cameraPos(vec2(WINDOW_WIDTH_PX / 2.0f, WINDOW_HEIGHT_PX / 2.0f))
	, zoom(2.5f)
	, env_positions({})
	, env_sizes({})
{
	// seeding rng with random device
	rng = std::default_random_engine(std::random_device()());
}

WorldSystem::~WorldSystem()
{
	// Destroy music components
	if (boss_music != nullptr)
		Mix_FreeMusic(boss_music);
	if (cyberpunk_music != nullptr)
		Mix_FreeMusic(cyberpunk_music);
	if (cyberpunk_combat_music != nullptr)
		Mix_FreeMusic(cyberpunk_combat_music);
	if (desert_music != nullptr)
		Mix_FreeMusic(desert_music);
	if (desert_combat_music != nullptr)
		Mix_FreeMusic(desert_combat_music);
	if (underwater_music != nullptr)
		Mix_FreeMusic(underwater_music);
	if (underwater_combat_music != nullptr)
		Mix_FreeMusic(underwater_combat_music);

	if (jump_sound != nullptr)
		Mix_FreeChunk(jump_sound);
	if (shoot_sound != nullptr)
		Mix_FreeChunk(shoot_sound);
	if (enemy_death_sound != nullptr)
		Mix_FreeChunk(enemy_death_sound);
	if (item_sound != nullptr)
		Mix_FreeChunk(item_sound);
	if (buff_sound != nullptr)
		Mix_FreeChunk(buff_sound);
	if (damage_sound != nullptr)
		Mix_FreeChunk(damage_sound);
	if (game_over_sound != nullptr)
		Mix_FreeChunk(game_over_sound);
	if (game_clear_sound != nullptr)
		Mix_FreeChunk(game_clear_sound);
	if (select_sound != nullptr)
		Mix_FreeChunk(select_sound);
	if (reload_sound != nullptr)
		Mix_FreeChunk(reload_sound);
	Mix_CloseAudio();

	// Destroy all created components
	registry.clear_all_components();

	// Close the window
	glfwDestroyWindow(window);
}

// Debugging
namespace {
void glfw_err_cb(int error, const char* desc) { std::cerr << error << ": " << desc << std::endl; }
}

// call to close the window, wrapper around GLFW commands
void WorldSystem::close_window() { glfwSetWindowShouldClose(window, GLFW_TRUE); }

// World initialization
// Note, this has a lot of OpenGL specific things, could be moved to the renderer
GLFWwindow* WorldSystem::create_window()
{

	///////////////////////////////////////
	// Initialize GLFW
	glfwSetErrorCallback(glfw_err_cb);
	if (!glfwInit()) {
		std::cerr << "ERROR: Failed to initialize GLFW in world_system.cpp" << std::endl;
		return nullptr;
	}

	//-------------------------------------------------------------------------
	// If you are on Linux or Windows, you can change these 2 numbers to 4 and 3 and
	// enable the glDebugMessageCallback to have OpenGL catch your mistakes for you.
	// GLFW / OGL Initialization
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
#if __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
	glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);
	// CK: setting GLFW_SCALE_TO_MONITOR to true will rescale window but then you must handle
	// different scalings glfwWindowHint(GLFW_SCALE_TO_MONITOR, GL_TRUE);		// GLFW 3.3+
	glfwWindowHint(GLFW_SCALE_TO_MONITOR, GL_FALSE); // GLFW 3.3+

	// Create the main window (for rendering, keyboard, and mouse input)
	window = glfwCreateWindow(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX, "Intro Screen", nullptr, nullptr);
	if (window == nullptr) {
		std::cerr << "ERROR: Failed to glfwCreateWindow in world_system.cpp" << std::endl;
		return nullptr;
	}

	// Setting callbacks to member functions (that's why the redirect is needed)
	// Input is handled using GLFW, for more info see
	// http://www.glfw.org/docs/latest/input_guide.html
	glfwSetWindowUserPointer(window, this);
	auto key_redirect = [](GLFWwindow* wnd, int _0, int _1, int _2, int _3) {
		((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_key(_0, _1, _2, _3);
	};
	auto cursor_pos_redirect = [](GLFWwindow* wnd, double _0, double _1) {
		((WorldSystem*)glfwGetWindowUserPointer(wnd))->on_mouse_move({ _0, _1 });
	};
	auto mouse_button_pressed_redirect = [](GLFWwindow* wnd, int _button, int _action, int _mods) {
		((WorldSystem*)glfwGetWindowUserPointer(wnd))
			->on_mouse_button_pressed(_button, _action, _mods);
	};

	glfwSetKeyCallback(window, key_redirect);
	glfwSetCursorPosCallback(window, cursor_pos_redirect);
	glfwSetMouseButtonCallback(window, mouse_button_pressed_redirect);

	return window;
}

bool WorldSystem::start_and_load_sounds()
{

	//////////////////////////////////////
	// Loading music and sounds with SDL
	if (SDL_Init(SDL_INIT_AUDIO) < 0) {
		fprintf(stderr, "Failed to initialize SDL Audio");
		return false;
	}

	if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) == -1) {
		fprintf(stderr, "Failed to open audio device");
		return false;
	}

	boss_music = Mix_LoadMUS(audio_path("boss_bgm.wav").c_str());
	cyberpunk_music = Mix_LoadMUS(audio_path("cyberpunk_bgm.wav").c_str());
	cyberpunk_combat_music = Mix_LoadMUS(audio_path("cyberpunk_combat_bgm.wav").c_str());
	desert_music = Mix_LoadMUS(audio_path("desert_bgm.wav").c_str());
	desert_combat_music = Mix_LoadMUS(audio_path("desert_combat_bgm.wav").c_str());
	underwater_music = Mix_LoadMUS(audio_path("underwater_bgm.wav").c_str());
	underwater_combat_music = Mix_LoadMUS(audio_path("underwater_combat_bgm.wav").c_str());

	if (boss_music == nullptr || cyberpunk_music == nullptr || desert_music == nullptr
		|| underwater_music == nullptr || cyberpunk_combat_music == nullptr
		|| desert_combat_music == nullptr || underwater_combat_music == nullptr) {
		// fprintf(stderr,
		// 	"Failed to load sounds\n %s\n %s\n %s\n make sure the data directory is present",
		// 	audio_path("music.wav").c_str(), audio_path("chicken_dead.wav").c_str(),
		// 	audio_path("chicken_eat.wav").c_str());
		fprintf(stderr, "Failed to load bgms!\n");
		return false;
	}

	jump_sound = Mix_LoadWAV(audio_path("jump.wav").c_str());
	shoot_sound = Mix_LoadWAV(audio_path("shoot.wav").c_str());
	enemy_death_sound = Mix_LoadWAV(audio_path("enemy_death.wav").c_str());
	item_sound = Mix_LoadWAV(audio_path("item.wav").c_str());
	buff_sound = Mix_LoadWAV(audio_path("buff.wav").c_str());

	damage_sound = Mix_LoadWAV(audio_path("damage.wav").c_str());
	game_over_sound = Mix_LoadWAV(audio_path("game_over.wav").c_str());
	game_clear_sound = Mix_LoadWAV(audio_path("game_clear.wav").c_str());
	select_sound = Mix_LoadWAV(audio_path("select.wav").c_str());
	reload_sound = Mix_LoadWAV(audio_path("reload.wav").c_str());

	if (jump_sound == nullptr || shoot_sound == nullptr || enemy_death_sound == nullptr
		|| item_sound == nullptr || buff_sound == nullptr || damage_sound == nullptr
		|| game_over_sound == nullptr || game_clear_sound == nullptr || select_sound == nullptr
		|| reload_sound == nullptr) {
		fprintf(stderr, "Failed to load sound effects!\n");
		return false;
	}

	return true;
}

void WorldSystem::init(RenderSystem* renderer_arg, bool loadSaved)
{

	this->renderer = renderer_arg;
	std::cout << "Starting music..." << std::endl;
	Mix_PlayMusic(cyberpunk_music, -1);

	// Set all states to default
	restart_game();
}

float distanceBetween(const vec2& point1, const vec2& point2)
{
	float dx = point1.x - point2.x;
	float dy = point1.y - point2.y;
	return sqrt(dx * dx + dy * dy);
}

struct EnemyAI {
	static EnemyState getNextState(Enemy& enemy, float distToPlayer)
	{
		Player& player = registry.players.get(registry.players.entities[0]);
		if (enemy.is_boss || !player.visible)
			return EnemyState::Idle;
		float detectionRange = 300;
		if (enemy.type == ENEMY_TYPE::Ranged) {
			if (distToPlayer < 150.f)
				return EnemyState::Retreating;
			if (distToPlayer < 300.f)
				return EnemyState::Attacking;
			// return EnemyState::Chasing;
		}

		if (enemy.type == ENEMY_TYPE::Melee) {
			if (distToPlayer < 300.f)
				return EnemyState::Chasing;
			// return EnemyState::Chasing;
		}

		return EnemyState::Idle;
	}
};

// bool isSightClear(vec2 start, vec2 end)
// {
// 	const int STEPS = 100; // Adjust for precision
// 	vec2 direction = normalize(end - start);
// 	float distance = length(end - start);

// 	for (int i = 0; i <= STEPS; i++)
// 	{
// 		vec2 point = start + direction * (distance * (i / (float)STEPS));

// 		// Convert point to grid coordinates if using a tilemap
// 		int tile_x = (int)(point.x / 5.f);
// 		int tile_y = (int)(point.y / 5.f);

// 		for (Entity entity : registry.environments.entities)
// 		{
// 			// std::cout << "Entity Pos: " << registry.motions.get(entity).position.x << ", " <<
// registry.motions.get(entity).position.y << std::endl;
// 			// std::cout << "Whats actually there Pos: " << tile_x * GRID_CELL_WIDTH_PX << ", " <<
// tile_y * GRID_CELL_HEIGHT_PX << std::endl; 			if (registry.motions.get(entity).position.x
// == tile_x
// * GRID_CELL_WIDTH_PX && registry.motions.get(entity).position.y == tile_y * GRID_CELL_HEIGHT_PX)
// 			{
// 				return false;
// 			}
// 		}
// 	}

// 	return true; // No obstacles in the way
// }

float randomFloat(float min, float max)
{
	return min + (max - min) * (static_cast<float>(rand()) / static_cast<float>(RAND_MAX));
}

// Update our game world
bool WorldSystem::step()
{
	if (showIntroScreen || showCharacterSelectScreen) {
		return true;
	}

	if (tutorial) {
		if (registry.textBox.size() == 0 && part == 1) {
			createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::TEXTBOX1, { 300, 100 });
		}
		if (registry.textBox.size() == 0 && part == 13) {

			createText(renderer, { 200, 700 }, TEXTURE_ASSET_ID::KEYS, { 300, 100 });
			part = 14;
		}
	}
	if (isGameOver) {
		if (!registry.screenStates.components.empty()) { // Ensure there's a screen state
			ScreenState& screen = registry.screenStates.components[0];
			if (screen.darken_screen_factor < 0.7f) {
				screen.darken_screen_factor += 0.003f;
			}
		}
		return true;
	}

	if (WorldSystem::biome == "desert") {
		fireCountTimer += elapsed_ms / 1000.f;

		if (fireCountTimer >= 3.0f && !(tutorial && WorldSystem::level == 2)) {
			WorldSystem::fire_count = std::min(WorldSystem::fire_count + 1, 5);
			fireCountTimer = 0.f;
		}

		if (WorldSystem::fire_count == 5 && !tutorial) {
			fireDamageTimer += elapsed_ms / 1000.f;

			if (fireDamageTimer >= 5.0f) {
				Entity playerEntity = registry.players.entities[0];
				Player& player = registry.players.get(playerEntity);
				player.health -= 10;

				fireDamageTimer -= 5.0f;
			}
		}
	}

	// invincibility
	for (Entity playerEntity : registry.players.entities) {
		Player& player = registry.players.get(playerEntity);
		if (player.invincibility_timer > 0.f) {
			player.invincibility_timer -= elapsed_ms / 1000.f;
			if (player.invincibility_timer < 0.f) {
				player.invincibility_timer = 0.f;
			}
			// std::cout << " invincibility_timer: " << player.invincibility_timer << std::endl;
		}
	}

	Entity& playerEntity = registry.players.entities[0];
	Player& player = registry.players.get(playerEntity);
	Motion& player_motion = registry.motions.get(playerEntity);

	// out of bounds
	if (player_motion.position.y > WINDOW_HEIGHT_PX) {
		player.health = 0;

		std::cout << "out of bounds!!" << std::endl;
	}

	if (player.health <= 0) {
		createLose(renderer);
		WorldSystem::lose = true;
		isGameOver = true;
		renderer->setCamera({ 750, 450 }, 1.0f);
		for (Entity i : registry.enemies.entities) {
			registry.motions.get(i).velocity = { 0.f, 0.f };
		}
		for (Entity p : registry.projectiles.entities) {
			registry.motions.get(p).velocity = { 0.f, 0.f };
		}

		return true;
	}

	// Move item up & down using linear interpolation
	auto& item_registry = registry.items;
	for (uint i = 0; i < registry.items.size(); i++) {
		Entity& item_entity = registry.items.entities[i];
		Motion& item_motion = registry.motions.get(item_entity);
		Item& item = registry.items.get(item_entity);

		float t = 0.5f * (1 + sin(2 * M_PI * accumulated_ms / 1000.0f / item.loop_duration_sec));

		float y_top = item.y_pos - ITEM_MOVEMENT_RANGE;
		float y_bottom = item.y_pos + ITEM_MOVEMENT_RANGE;

		item_motion.position.y = lerp(y_top, y_bottom, t);
	}

	// Handle Item duration
	if (player.item_timer > 0) {
		// std::cout << "Player Item Timer: " << player.item_timer << std::endl;
		player.item_timer -= elapsed_ms / 1000;
	} else {
		player.attackDamage = 10;
		player.curr_speed = PLAYER_VELOCITY;
		player.visible = true;
		player.curr_effect = ITEM_EFFECT::NONE;
	}

	// State Machine
	const float SHOOTING_COOLDOWN = 1.0f;
	const float ENEMY_SHOOT_RANGE = 300.0f;
	const float ENEMY_BULLET_SPEED = 250.0f;

	bool combat_detected = false;

	for (Entity enemyEntity : registry.enemies.entities) {
		Enemy& enemy = registry.enemies.get(enemyEntity);
		if (enemy.biome != WorldSystem::biome) {
			continue;
		}
		Motion& enemy_motion = registry.motions.get(enemyEntity);

		if (enemy.is_boss)
			continue;

		float dx = enemy_motion.position.x - player_motion.position.x;
		float dy = enemy_motion.position.y - player_motion.position.y;
		float distToPlayer = sqrt(dx * dx + dy * dy);

		// bool canSee = isSightClear(enemy_motion.position, player_motion.position);

		// Get the next state from the decision tree
		enemy.state = EnemyAI::getNextState(enemy, distToPlayer);

		switch (enemy.state) {
		case EnemyState::Idle:
			// enemy_motion.velocity = vec2(0.f, 0.f);
			break;

		case EnemyState::Chasing:
			enemy_motion.velocity
				= normalize(player_motion.position - enemy_motion.position) * 150.f;

			combat_detected = true;
			break;

		case EnemyState::Attacking:
			combat_detected = true;
			if (enemy.shoot_timer <= 0.f) {
				if (enemy.has_tracking) {
					// Decision Tree based on the health of neighboring enemies
					bool shouldHeal = false;
					Entity allyToHeal;

					for (Entity otherEntity : registry.enemies.entities) {
						if (otherEntity == enemyEntity)
							continue; // Skip itself

						Enemy& otherEnemy = registry.enemies.get(otherEntity);
						Motion& otherMotion = registry.motions.get(otherEntity);

						float dx = otherMotion.position.x - enemy_motion.position.x;
						float dy = otherMotion.position.y - enemy_motion.position.y;
						float distance = sqrt(dx * dx + dy * dy);

						if (distance < 200.f
							&& otherEnemy.health
								< INVADER_HEALTH) { // Check if ally is close & damaged
							shouldHeal = true;
							allyToHeal = otherEntity;
							break; // Prioritize first damaged ally found
						}
					}

					if (shouldHeal) {
						// Heal the nearby damaged enemy
						Enemy& ally = registry.enemies.get(allyToHeal);
						ally.health = std::min(100.f, ally.health + 20.f); // Heal but not over max

						std::cout << "Heal" << std::endl;
					} else {
						// Shoot at the player
						vec2 directionToPlayer
							= normalize(player_motion.position - enemy_motion.position);
						vec2 bullet_velocity = directionToPlayer * ENEMY_BULLET_SPEED;
						createProjectile(enemy_motion.position, vec2(10.f, 10.f), bullet_velocity,
							1, false, PROJECTILE_DAMAGE);
					}
				} else {
					// Normal shooting behavior
					vec2 directionToPlayer
						= normalize(player_motion.position - enemy_motion.position);
					vec2 bullet_velocity = directionToPlayer * ENEMY_BULLET_SPEED;
					createProjectile(enemy_motion.position, vec2(10.f, 10.f), bullet_velocity, 1,
						false, PROJECTILE_DAMAGE);
				}

				enemy.shoot_timer = SHOOTING_COOLDOWN;
			}
			break;

		case EnemyState::Retreating:
			enemy_motion.velocity
				= normalize(enemy_motion.position - player_motion.position) * 150.f;
			break;
		}

		// Reduce shoot timer
		enemy.shoot_timer = std::max(0.f, enemy.shoot_timer - elapsed_ms / 1000.f);
	}

	std::cout << "Is in combat: " << is_in_combat << std::endl;
	std::cout << "Biome: " << biome << std::endl;
	// For complex assets, such as music that changes when the player is in/out of combat
	if (is_in_combat != combat_detected) {
		Mix_FadeOutMusic(1000); // 500ms fade out
		was_in_combat = is_in_combat;
		is_in_combat = combat_detected;
	}
	if (is_in_combat != was_in_combat) {
		Mix_Music* desired_music = nullptr;

		if (is_in_combat) {
			if (biome == "cyberpunk")
				desired_music = cyberpunk_combat_music;
			else if (biome == "desert")
				desired_music = desert_combat_music;
			else if (biome == "ocean")
				desired_music = underwater_combat_music;
		} else {
			if (biome == "cyberpunk")
				desired_music = cyberpunk_music;
			else if (biome == "desert")
				desired_music = desert_music;
			else if (biome == "ocean")
				desired_music = underwater_music;
		}

		if (desired_music && !Mix_PlayingMusic()) {
			Mix_FadeInMusic(desired_music, -1, 1000); // 500ms fade in
		}
	}

	// Check for game over condition
	// for (Entity invader : registry.invaders.entities) {
	// 	Motion& invader_motion = registry.motions.get(invader);
	// 	if (invader_motion.position.x > WINDOW_WIDTH_PX) {
	// 		isGameOver = true;

	// 		// Stop all invaders
	// 		for (Entity i : registry.invaders.entities) {
	// 			registry.motions.get(i).velocity = {0.f, 0.f};
	// 		}
	// 		// Stop all projectiles
	// 		for (Entity p : registry.projectiles.entities) {
	// 			registry.motions.get(p).velocity = {0.f, 0.f};
	// 		}
	// 		// Disable all towers
	// 		for (Entity t : registry.towers.entities) {
	// 			registry.towers.get(t).timer_ms = 999999.f;
	// 		}

	// 		return true;
	// 	}
	// }

	// Calculate FPS with protection against division by zero and smoothing
	float fps = 0.0f;
	if (elapsed_ms > 0.0f) {
		static float fps_history[10] = { 0 }; // Keep history for smoothing
		static int fps_index = 0;

		// Calculate current FPS
		float current_fps = 1000.0f / elapsed_ms;

		// Store in history array
		fps_history[fps_index] = current_fps;
		fps_index = (fps_index + 1) % 10;

		// Calculate average FPS from history
		float total = 0.0f;
		for (int i = 0; i < 10; i++) {
			total += fps_history[i];
		}
		fps = total / 10.0f;

		// Cap FPS display at a reasonable value for readability
		if (fps > 9999.0f)
			fps = 9999.0f;
	}
	int total_seconds = static_cast<int>(accumulated_ms / 1000.0f);
	int minutes = total_seconds / 60;
	int seconds = total_seconds % 60;

	// Updating window title with points
	std::stringstream title_ss;
	title_ss << "Points: " << points << " - FPS: " << static_cast<int>(fps);
	glfwSetWindowTitle(window, title_ss.str().c_str());

	// Remove debug info from the last step
	while (registry.debugComponents.entities.size() > 0)
		registry.remove_all_components_of(registry.debugComponents.entities.back());

	// Removing out of screen entities
	auto& motions_registry = registry.motions;

	// Remove entities that leave the screen on the left side
	// Iterate backwards to be able to remove without unterfering with the next object to visit
	// (the containers exchange the last element with the current)
	for (int i = (int)motions_registry.components.size() - 1; i >= 0; --i) {
		Motion& motion = motions_registry.components[i];
		if (motion.position.x + abs(motion.scale.x) < 0.f) {
			if (!registry.players.has(motions_registry.entities[i])) // don't remove the player
				registry.remove_all_components_of(motions_registry.entities[i]);
		}
	}
	ScreenState& screen = registry.screenStates.components[0];
	screen.darken_screen_factor = -1;

	// Code for moving Camera to follow player
	if (!registry.players.entities.empty()) {
		Motion& playerMotion = registry.motions.get(registry.players.entities[0]);
		vec2 playerPos = playerMotion.position;

		float halfViewWidth = (WINDOW_WIDTH_PX / 2.0f) / zoom;
		float halfViewHeight = (WINDOW_HEIGHT_PX / 2.0f) / zoom;

		// Make sure camera is within boundary
		float camX = std::clamp(playerPos.x, 0 + halfViewWidth, WINDOW_WIDTH_PX - halfViewWidth);
		float camY = std::clamp(playerPos.y, 0 + halfViewHeight, WINDOW_HEIGHT_PX - halfViewHeight);
		cameraPos = vec2(camX, camY);
	}

	if (tutorial && part == 11) {
		renderer->setCamera({ 1200, 200 }, zoom);
		return true;
	}
	if (tutorial && part == 10) {
		renderer->setCamera({ 700, 700 }, zoom);
		return true;
	}
	// if (tutorial && part == 6) {
	// 	renderer->setCamera({ 1200, 200 }, zoom);
	// 	return true;
	// }

	// reload cooldown
	if (!registry.players.entities.empty()) {
		Player& player = registry.players.get(playerEntity);
		if (player.reloadCooldown > 0.0f) {
			player.reloadCooldown -= elapsed_ms;
			if (player.reloadCooldown < 0.0f)
				player.reloadCooldown = 0.0f;
		}
	}

	renderer->setCamera(cameraPos, zoom);
	if (WorldSystem::biome == "ocean") {
		spawnTimer += elapsed_ms;
	}

	if (spawnTimer >= 5000.f && WorldSystem::biome == "ocean") {
		spawnTimer -= 5000.f;
		if (!registry.players.entities.empty()) {
			Entity player = registry.players.entities[0];
			Motion& playerMotion = registry.motions.get(player);

			for (int i = 0; i < 5; i++) {
				// If the bubbles spawn from same position then they will overlap
				// add random offset to avoid overlapping
				// random makes it look better
				float offsetX = randomFloat(BUBBLE_OFFSET_X_MIN, BUBBLE_OFFSET_X_MAX);
				float offsetY = randomFloat(BUBBLE_OFFSET_Y_MIN, BUBBLE_OFFSET_Y_MAX);
				vec2 spawnPos = playerMotion.position + vec2(offsetX, offsetY);
				createBubble(renderer, spawnPos);
			}
		}
	}

	if (extra_help_text) {
		registry.remove_all_components_of(extra_help_text);
	}

	accumulated_ms += elapsed_ms; // Make sure this is updating the class member

	return true;
}

/*
We decided to implement our linear interpolation for the item movement. Items will be moving up and
down on the map before the player gets the item. The up and down motion is what we used linear
interpolation on. It takes in starting position and target position. By multiplying by time, it will
achive linear movement.
*/
float WorldSystem::lerp(float startPos, float endPos, float t)
{
	return startPos * (1 - t) + endPos * t;
}

// Reset the world state to its initial state
void WorldSystem::restart_game()
{
	WorldSystem::win = false;
	WorldSystem::lose = false;
	fire_count = 0;
	std::cout << "Restarting..." << std::endl;
	isGameOver = false;
	// Debugging for memory/component leaks
	registry.list_all_components();

	points = 0;
	accumulated_ms = 0.f; // Reset accumulated time

	// Remove all entities that we created
	while (registry.motions.entities.size() > 0)
		registry.remove_all_components_of(registry.motions.entities.back());

	// debugging for memory/component leaks
	registry.list_all_components();

	levelIndex = 1;
	WorldSystem::biome = "cyberpunk";
	WorldSystem::biomes = { "ocean", "cyberpunk", "desert" };
	WorldSystem::playerPosCyberpunk = PLAYER_STARTING_POS;
	WorldSystem::playerPosOcean = PLAYER_STARTING_POS;
	WorldSystem::playerPosDesert = PLAYER_STARTING_POS;

	createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
	createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
	createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	LoadLevel1();
}

// Compute collisions between entities
void WorldSystem::handle_collisions()
{
	ComponentContainer<Collision>& collision_container = registry.collisions;

	for (uint i = 0; i < collision_container.components.size(); i++) {
		Entity a = collision_container.entities[i];
		Entity b = collision_container.components[i].other;
		// projectile vs enemy - Friendly fire is on
		// boss bullets can not hit other enemies
		if (registry.projectiles.has(a) && registry.enemies.has(b)) {
			Projectile& proj = registry.projectiles.get(a);

			// If shot by boss, then no friendly fire
			// FRIENDLY FIRE IS OFF - easier to search for this code with this comment
			if (proj.shotBy == 2 || proj.shotBy == 1) {
				continue;
			}
			Enemy& enemy = registry.enemies.get(b);
			enemy.health -= proj.damage;
			registry.remove_all_components_of(a);

			if (enemy.health <= 0) {
				// If on level 2 and killed the boss then create door for next level
				if (enemy.is_boss && levelIndex == 4) {
					createGoalDoor(renderer, vec2 { 1450, 800 }, vec2 { 100, 150 });
				}

				Enemy& enemy = registry.enemies.get(b);
				enemy.health -= proj.damage;
				registry.remove_all_components_of(a);

				if (enemy.health <= 0) {
					Entity deadEnemy = b;
					registry.remove_all_components_of(deadEnemy);
					points++;
					if (WorldSystem::level > 4) {
						for (Entity other_enemy_entity : registry.enemies.entities) {
							if (!registry.enemies.has(other_enemy_entity))
								continue;
							if (other_enemy_entity == deadEnemy)
								continue;
							Enemy& other_enemy = registry.enemies.get(other_enemy_entity);
							if (!other_enemy.has_tracking) {
								other_enemy.has_tracking = true;
								registry.renderRequests.remove(other_enemy_entity);
								registry.renderRequests.insert(other_enemy_entity,
									{ TEXTURE_ASSET_ID::GHOST, EFFECT_ASSET_ID::TEXTURED,
										GEOMETRY_BUFFER_ID::SPRITE });
							}
						}
					}
					Mix_PlayChannel(-1, enemy_death_sound, 0);
				}
			}
		} else if (registry.projectiles.has(b) && registry.enemies.has(a)) {

			Projectile& proj = registry.projectiles.get(b);
			// If shot by boss, then no friendly fire
			// FRIENDLY FIRE IS OFF - easier to search for this code with this comment
			if (proj.shotBy == 2 || proj.shotBy == 1) {
				continue;
			}
			Enemy& enemy = registry.enemies.get(a);
			enemy.health -= proj.damage;
			registry.remove_all_components_of(b);

			if (enemy.health <= 0) {
				// If on level 2 and killed the boss then create door for next level
				if (enemy.is_boss && levelIndex == 4) {
					createGoalDoor(renderer, vec2 { 1450, 800 }, vec2 { 100, 150 });
				}
				Enemy& enemy = registry.enemies.get(a);
				enemy.health -= proj.damage;
				registry.remove_all_components_of(b);

				if (enemy.health <= 0) {
					Entity deadEnemy = a;
					registry.remove_all_components_of(deadEnemy);
					points++;
					if (WorldSystem::level > 4) {
						for (Entity other_enemy_entity : registry.enemies.entities) {
							if (!registry.enemies.has(other_enemy_entity))
								continue;
							if (other_enemy_entity == deadEnemy)
								continue;
							Enemy& other_enemy = registry.enemies.get(other_enemy_entity);
							if (!other_enemy.has_tracking) {
								other_enemy.has_tracking = true;
								registry.renderRequests.remove(other_enemy_entity);
								registry.renderRequests.insert(other_enemy_entity,
									{ TEXTURE_ASSET_ID::GHOST, EFFECT_ASSET_ID::TEXTURED,
										GEOMETRY_BUFFER_ID::SPRITE });
							}
						}
					}
					Mix_PlayChannel(-1, enemy_death_sound, 0);
				}
			}
		}

		// projectile vs environment collision
		if (registry.projectiles.has(a) && registry.environments.has(b)) {
			registry.remove_all_components_of(a);
		} else if (registry.projectiles.has(b) && registry.environments.has(a)) {
			registry.remove_all_components_of(b);
		}

		// enemy vs environment
		if (registry.enemies.has(a) && registry.environments.has(b)) {
			// registry.remove_all_components_of(a);
			Motion& motion = registry.motions.get(a);
		} else if (registry.environments.has(a) && registry.enemies.has(b)) {
			// registry.remove_all_components_of(b);
			Motion& motion = registry.motions.get(b);
			motion.velocity.x = -motion.velocity.x;
			motion.velocity.y = -motion.velocity.y;
		}

		// Player vs Item collision
		if (registry.players.has(a) && registry.items.has(b)) {
			Player& player = registry.players.get(a);
			Motion& motion = registry.motions.get(a);
			Item& item = registry.items.get(b);

			player.item_timer = 5.f;
			player.attackDamage = 10;
			player.curr_speed = PLAYER_VELOCITY;
			player.visible = true;

			// TODO FIX ITEMS
			switch (item.effect) {
			case ITEM_EFFECT::STRENGTH:
				// Add strength effect to the player
				std::cout << "Acquired: Strength" << std::endl;
				player.attackDamage = 30;
				player.curr_effect = ITEM_EFFECT::STRENGTH;
				break;
			case ITEM_EFFECT::AGILITY:
				// Add agility effect to the player
				std::cout << "Acquired: Agility" << std::endl;
				player.curr_speed = 400;
				player.curr_effect = ITEM_EFFECT::AGILITY;
				break;
			case ITEM_EFFECT::INVISIBILITY:
				// Add invisibility effect to the player
				std::cout << "Acquired: Invisiblity" << std::endl;
				player.visible = false;
				player.curr_effect = ITEM_EFFECT::INVISIBILITY;
				break;
			case ITEM_EFFECT::HEALTH:
				// Add health effect to the player
				std::cout << "Acquired: Health" << std::endl;

				player.health = std::min(player.health + 50, PLAYER_HEALTH);
				break;
			case ITEM_EFFECT::KEY:
				keyCounter++;
				break;
			}
			// std::cout << "Entity ID: " << b << std::endl;
			if (item.effect == ITEM_EFFECT::KEY || item.effect == ITEM_EFFECT::HEALTH) {
				Mix_PlayChannel(-1, item_sound, 0);
			} else {
				Mix_PlayChannel(-1, buff_sound, 0);
			}

			registry.remove_all_components_of(b);
		} else if (registry.players.has(b) && registry.items.has(a)) {
			Player& player = registry.players.get(b);
			Motion& motion = registry.motions.get(b);
			Item& item = registry.items.get(a);
			player.item_timer = 5.f;
			player.attackDamage = 10;

			player.visible = true;

			// TODO FIX ITEMS
			switch (item.effect) {
			case ITEM_EFFECT::STRENGTH:
				// Add strength effect to the player
				std::cout << "Acquired: Strength" << std::endl;
				player.attackDamage = 30;
				player.curr_effect = ITEM_EFFECT::STRENGTH;
				break;
			case ITEM_EFFECT::AGILITY:
				// Add agility effect to the player
				std::cout << "Acquired: Agility" << std::endl;
				player.curr_speed = 400;
				player.curr_effect = ITEM_EFFECT::AGILITY;
				break;
			case ITEM_EFFECT::INVISIBILITY:
				// Add invisibility effect to the player
				std::cout << "Acquired: Invisiblity" << std::endl;
				player.visible = false;
				player.curr_effect = ITEM_EFFECT::INVISIBILITY;
				break;
			case ITEM_EFFECT::HEALTH:
				// Add health effect to the player
				std::cout << "Acquired: Health" << std::endl;
				player.health = std::min(player.health + 50, PLAYER_HEALTH);
				break;
			case ITEM_EFFECT::KEY:
				keyCounter++;
				break;
			}

			if (item.effect == ITEM_EFFECT::KEY || item.effect == ITEM_EFFECT::HEALTH) {
				Mix_PlayChannel(-1, item_sound, 0);
			} else {
				Mix_PlayChannel(-1, buff_sound, 0);
			}
			registry.remove_all_components_of(a);
		}

		// enemy vs door collision
		if (registry.enemies.has(a) && registry.goalDoors.has(b)) {
			Enemy& enemy = registry.enemies.get(a);
			Motion& enemy_motion = registry.motions.get(a);

			// Reverse the enemy's velocity to make them bounce off the door
			enemy_motion.velocity.x = -enemy_motion.velocity.x;
			enemy_motion.velocity.y = -enemy_motion.velocity.y;

			// Add a small push back to prevent sticking to the door
			if (abs(enemy_motion.velocity.x) < 10.0f && abs(enemy_motion.velocity.y) < 10.0f) {
				// If velocity is very low, give a minimum push back
				vec2 push_direction
					= normalize(enemy_motion.position - registry.motions.get(b).position);
				enemy_motion.position += push_direction * 5.0f;
			}
		} else if (registry.enemies.has(b) && registry.goalDoors.has(a)) {
			Enemy& enemy = registry.enemies.get(b);
			Motion& enemy_motion = registry.motions.get(b);

			// Reverse the enemy's velocity to make them bounce off the door
			enemy_motion.velocity.x = -enemy_motion.velocity.x;
			enemy_motion.velocity.y = -enemy_motion.velocity.y;

			// Add a small push back to prevent sticking to the door
			if (abs(enemy_motion.velocity.x) < 10.0f && abs(enemy_motion.velocity.y) < 10.0f) {
				// If velocity is very low, give a minimum push back
				vec2 push_direction
					= normalize(enemy_motion.position - registry.motions.get(a).position);
				enemy_motion.position += push_direction * 5.0f;
			}
		}

		// projectile vs player collision
		if (registry.projectiles.has(a) && registry.players.has(b)) {
			Projectile& proj = registry.projectiles.get(a);
			// If bullet is shot by player then don't damage player
			if (proj.shotBy == 0) {
				continue;
			}

			Player& player = registry.players.get(b);

			// Check if the player is invincible
			// if the player is not invincible, then take damage
			if (player.invincibility_timer <= 0.f) {
				player.health -= 10;
				player.invincibility_timer = 1.0f;
				Mix_PlayChannel(-1, damage_sound, 0);
			}

			registry.remove_all_components_of(a);

			if (player.health <= 0) {
				renderer->setCamera({ 750, 450 }, 1.0f);
				createLose(renderer);
				WorldSystem::lose = true;
				registry.remove_all_components_of(a);

				Mix_PlayChannel(-1, game_over_sound, 0);
			}
		} else if (registry.projectiles.has(b) && registry.players.has(a)) {
			Projectile& proj = registry.projectiles.get(b);
			// If bullet is shot by player then don't damage player
			if (proj.shotBy == 0) {
				continue;
			}
			Player& player = registry.players.get(a);

			// if the player is not invincible,
			if (player.invincibility_timer <= 0.f) {
				player.health -= 10;
				player.invincibility_timer = 1.0f;
				Mix_PlayChannel(-1, damage_sound, 0);
			}

			registry.remove_all_components_of(b);

			if (player.health <= 0) {
				renderer->setCamera({ 750, 450 }, 1.0f);
				createLose(renderer);
				registry.remove_all_components_of(b);

				Mix_PlayChannel(-1, game_over_sound, 0);
			}
		}

		// player vs enemy collision
		if (registry.players.has(a) && registry.enemies.has(b)) {
			Player& player = registry.players.get(a);
			Enemy& enemy = registry.enemies.get(b);

			if (enemy.biome != WorldSystem::biome) {
				continue;
			}

			// if the player is not invincible,
			if (player.invincibility_timer <= 0.f) {
				player.health -= 10;
				player.invincibility_timer = 1.0f;

				Mix_PlayChannel(-1, damage_sound, 0);
			}

			// std::cout << "Player Health: " << player.health << std::endl;
		} else if (registry.players.has(b) && registry.enemies.has(a)) {
			Player& player = registry.players.get(b);
			Enemy& enemy = registry.enemies.get(a);

			if (enemy.biome != WorldSystem::biome) {
				continue;
			}
			if (player.invincibility_timer <= 0.f) {
				player.health -= 10;
				player.invincibility_timer = 1.0f;

				Mix_PlayChannel(-1, damage_sound, 0);
			}

			// std::cout << "Player Health: " << player.health << std::endl;
		}

		// projectile vs projectile
		// projectiles can break each other
		if (registry.projectiles.has(a) && registry.projectiles.has(b)) {
			registry.remove_all_components_of(a);
			registry.remove_all_components_of(b);
		} else if (registry.projectiles.has(b) && registry.projectiles.has(a)) {
			registry.remove_all_components_of(b);
			registry.remove_all_components_of(a);
		}

		// calc healthbar if player is hit
		if (registry.players.has(a)) {
			Player& player = registry.players.get(a);

		} else if (registry.players.has(b)) {
			Player& player = registry.players.get(b);
		}

		// player hits door
		if (registry.players.has(a) && registry.goalDoors.has(b)) {
			if (isBiomeEmptyOfEnemies()) {
				WorldSystem::biomes.erase(std::remove(WorldSystem::biomes.begin(),
											  WorldSystem::biomes.end(), WorldSystem::biome),
					WorldSystem::biomes.end());

				if (WorldSystem::biomes.size() > 0) {
					Mix_PlayChannel(-1, game_clear_sound, 0);
					ChangeBiome();
				} else {
					// TODO: Keep player health when moving to next level
					Entity playerEntity = registry.players.entities[0];
					int player_health = registry.players.get(playerEntity).health;

					if ((levelIndex == 3 && keyCounter == 3) || (levelIndex != 3 && levelIndex != 2)
						|| (levelIndex == 2 && keyCounter == 3)) {
						Mix_PlayChannel(-1, game_clear_sound, 0);
						levelIndex++;
						while (!registry.motions.entities.empty())
							registry.remove_all_components_of(registry.motions.entities.back());

						registry.remove_all_components_of(extra_help_text);
						while (!registry.goalDoors.entities.empty())
							registry.remove_all_components_of(registry.goalDoors.entities.back());
						fireCountTimer = 0.f;
						fireDamageTimer = 0.f;
						WorldSystem::fire_count = 0;
						switch (levelIndex) {
						case 2:
							if (WorldSystem::biomes.empty()) {
								std::cout << "ran empty" << std::endl;
								if (part == 13) {
									WorldSystem::tutorial = true;
								}
								WorldSystem::level = 2;
								keyCounter = 0;
								LoadLevel2(player_health);
							}
							break;
						case 3:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 3;
								keyCounter = 0;
								LoadLevel3(player_health);
							}
							break;
						case 4:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 4;
								keyCounter = 0;
								LoadLevel4(player_health);
							}
							break;
						case 5:
							WorldSystem::level = 5;
							keyCounter = 0;
							LoadLevel6(player_health);
							// restart_game();
							break;
						case 6:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 6;
								keyCounter = 0;
								LoadLevel7(player_health);
								// restart_game();
							}
							break;
						case 7:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 7;
								keyCounter = 0;
								LoadLevel8(player_health);
								// restart_game();
							}
							break;

						case 8:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 8;
								keyCounter = 0;
								LoadLevel9(player_health);
								// restart_game();
							}
							break;
						case 9:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 9;
								keyCounter = 0;
								LoadLevel10(player_health);
								// restart_game();
							}
							break;
						case 10:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 10;
								keyCounter = 0;
								LoadLevel11(player_health);
								// restart_game();
							}
							break;
						case 11:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 1;
								keyCounter = 0;
								// LoadLevel11(player_health);
								// createWin(renderer);
								// WorldSystem::win = true;
								restart_game();
							}
							break;
						default:
							// isGameOver = true;
							break;
						}
					} else {
						Entity e_door = b;
						if (registry.motions.has(e_door)) {
							Motion door_motion = registry.motions.get(e_door);
							if (extra_help_text) {
								registry.remove_all_components_of(extra_help_text);
							}
							extra_help_text = createText(renderer,
								{ door_motion.position.x - 250, door_motion.position.y },
								TEXTURE_ASSET_ID::ALL_KEYS, { 300, 100 });
						}
					}
				}
			} else {
				Entity e_door = b;
				if (registry.motions.has(e_door)) {
					Motion door_motion = registry.motions.get(e_door);
					if (extra_help_text) {
						registry.remove_all_components_of(extra_help_text);
					}
					extra_help_text = createText(renderer,
						{ door_motion.position.x - 250, door_motion.position.y },
						TEXTURE_ASSET_ID::STILL_ENEMY, { 300, 100 });
				}
			}
		} else if (registry.goalDoors.has(a) && registry.players.has(b)) {
			if (isBiomeEmptyOfEnemies()) {

				WorldSystem::biomes.erase(std::remove(WorldSystem::biomes.begin(),
											  WorldSystem::biomes.end(), WorldSystem::biome),
					WorldSystem::biomes.end());

				if (WorldSystem::biomes.size() > 0) {
					ChangeBiome();
					Mix_PlayChannel(-1, game_clear_sound, 0);
				} else {

					// TODO: Keep player health when moving to next level
					Entity playerEntity = registry.players.entities[0];
					int player_health = registry.players.get(playerEntity).health;

					if ((levelIndex == 3 && keyCounter == 3) || (levelIndex != 3 && levelIndex != 2)
						|| (levelIndex == 2 && keyCounter == 3)) {
						Mix_PlayChannel(-1, game_clear_sound, 0);

						while (!registry.motions.entities.empty())
							registry.remove_all_components_of(registry.motions.entities.back());
						levelIndex++;
						registry.remove_all_components_of(extra_help_text);

						fireCountTimer = 0.f;
						fireDamageTimer = 0.f;
						WorldSystem::fire_count = 0;
						while (!registry.goalDoors.entities.empty())
							registry.remove_all_components_of(registry.goalDoors.entities.back());
						switch (levelIndex) {
						case 2:
							std::cout << std::endl;
							if (WorldSystem::biomes.empty()) {
								std::cout << "ran empty" << std::endl;
								if (part == 13) {
									WorldSystem::tutorial = true;
								}
								WorldSystem::level = 2;
								keyCounter = 0;
								LoadLevel2(player_health);
							}
							break;
						case 3:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 3;
								keyCounter = 0;
								LoadLevel3(player_health);
							}
							break;
						case 4:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 4;
								keyCounter = 0;
								LoadLevel4(player_health);
							}
							break;
						case 5:
							WorldSystem::level = 5;
							keyCounter = 0;
							LoadLevel6(player_health);
							// restart_game();
							break;
						case 6:
							WorldSystem::level = 6;
							keyCounter = 0;
							LoadLevel7(player_health);
							// restart_game();
							break;
						case 7:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 7;
								keyCounter = 0;
								LoadLevel8(player_health);
								// restart_game();
							}
							break;
						case 8:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 8;
								keyCounter = 0;
								LoadLevel9(player_health);
								// restart_game();
							}
							break;
						case 9:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 9;
								keyCounter = 0;
								LoadLevel10(player_health);
								// restart_game();
							}
							break;
						case 10:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 10;
								keyCounter = 0;
								LoadLevel11(player_health);
								// restart_game();
							}
							break;
						case 11:
							if (WorldSystem::biomes.empty()) {
								WorldSystem::level = 1;
								keyCounter = 0;
								// LoadLevel11(player_health);
								// 	createWin(renderer);
								// 	WorldSystem::win = true;
								restart_game();
							}
							break;
						default:
							// isGameOver = true;
							break;
						}
					} else {
						Entity e_door = a;
						if (registry.motions.has(e_door)) {
							Motion door_motion = registry.motions.get(e_door);
							if (extra_help_text) {
								registry.remove_all_components_of(extra_help_text);
							}
							extra_help_text = createText(renderer,
								{ door_motion.position.x - 250, door_motion.position.y },
								TEXTURE_ASSET_ID::ALL_KEYS, { 300, 100 });
						}
					}
				}
			} else {
				Entity e_door = a;
				if (registry.motions.has(e_door)) {
					Motion door_motion = registry.motions.get(e_door);
					if (extra_help_text) {
						registry.remove_all_components_of(extra_help_text);
					}
					extra_help_text = createText(renderer,
						{ door_motion.position.x - 250, door_motion.position.y },
						TEXTURE_ASSET_ID::STILL_ENEMY, { 300, 100 });
				}
			}
		}
	}

	// remvoe all collision
	registry.collisions.clear();
}

bool WorldSystem::isBiomeEmptyOfEnemies()
{

	for (auto entity : registry.enemies.entities) {

		if (registry.enemies.has(entity)) {

			Enemy& enemy = registry.enemies.get(entity);

			if (enemy.biome == WorldSystem::biome) {
				return false;
			}
		}
	}
	return true;
}
// Should the game be over ?
bool WorldSystem::is_over() const { return bool(glfwWindowShouldClose(window)); }

// on key callback
void WorldSystem::on_key(int key, int, int action, int mod)
{

	if (showIntroScreen && action == GLFW_PRESS && key == GLFW_KEY_T) {
		showIntroScreen = false;
		showCharacterSelectScreen = true;
		tutorial = false;
		return;
	}

	if (showIntroScreen && action == GLFW_PRESS && key == GLFW_KEY_SPACE) {
		showIntroScreen = false;
		showCharacterSelectScreen = true; // Go to character selection
		// tutorial = false;
		return;
	}

	if (showIntroScreen && action == GLFW_PRESS && key == GLFW_KEY_L) {
		SaveLoadSystem saveLoad;
		if (saveLoad.loadState("savegame.json", *this)) {
			std::cout << "Game loaded successfully." << std::endl;
			showIntroScreen = false;
			showCharacterSelectScreen = false;
		} else {
			std::cout << "Failed to load saved game." << std::endl;
		}
		return;
	}

	// Handle character selection
	if (showCharacterSelectScreen && action == GLFW_PRESS) {
		if (key == GLFW_KEY_0 || key == GLFW_KEY_KP_0) {
			showCharacterSelectScreen = false;
			while (!registry.players.entities.empty()) {
				registry.remove_all_components_of(registry.players.entities.back());
			}
			Entity playerEntity = createPlayer(renderer, PLAYER_STARTING_POS, PLAYER_HEALTH);
			Player& player = registry.players.get(playerEntity);
			player.gender = 0; // Male
			return;
		} else if (key == GLFW_KEY_1 || key == GLFW_KEY_KP_1) {
			showCharacterSelectScreen = false;
			while (!registry.players.entities.empty()) {
				registry.remove_all_components_of(registry.players.entities.back());
			}
			Entity playerEntity = createPlayer(renderer, PLAYER_STARTING_POS, PLAYER_HEALTH);
			Player& player = registry.players.get(playerEntity);
			player.gender = 1; // female
			return;
		}
	}

	if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE) {
		close_window();
	}

	if (action == GLFW_RELEASE && key == GLFW_KEY_P) {
		int w, h;
		glfwGetWindowSize(window, &w, &h);
		restart_game();
	}

	Entity& playerEntity = registry.players.entities[0];
	Player& player = registry.players.get(playerEntity);
	Motion& motion = registry.motions.get(playerEntity);
	if (isGameOver) {
		return;
	}

	// k key for saving game state
	if (action == GLFW_PRESS && key == GLFW_KEY_K) {
		SaveLoadSystem saveLoad;
		std::cout << "tutorial: " << tutorial << ", part: " << part << std::endl;
		if (tutorial && part == 15) {
			std::cout << "ran inner" << std::endl;
			Entity textbox = registry.textBox.entities[0];
			registry.remove_all_components_of(textbox);
			part = 11;
			createText(renderer, { 1200, 100 }, TEXTURE_ASSET_ID::TEXTBOX5, { 300, 100 });
		}
		if (saveLoad.saveState("savegame.json", *this)) {
			std::cout << "save" << std::endl;
		} else {
			std::cerr << "failed to save" << std::endl;
		}
	}

	if (showIntroScreen || showCharacterSelectScreen) {
		return;
	}

	if (!(tutorial && WorldSystem::level == 2)) {
		// A Key
		if ((action == GLFW_PRESS || action == GLFW_REPEAT) && key == GLFW_KEY_A) {
			if (tutorial && part == 3) {
				std::cout << "left" << std::endl;
				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 4;
				createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::TEXTBOX4, { 300, 100 });
			}
			motion.scale = vec2({ -INVADER_BB_WIDTH, INVADER_BB_HEIGHT });
			motion.velocity.x = -player.curr_speed;
		} else if (action == GLFW_RELEASE && key == GLFW_KEY_A) {

			if (glfwGetKey(window, GLFW_KEY_D) != GLFW_PRESS)
				motion.velocity.x = 0;
		}

		// D Key
		if ((action == GLFW_PRESS || action == GLFW_REPEAT) && key == GLFW_KEY_D) {
			if (tutorial && part == 2) {
				std::cout << "right" << std::endl;
				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 3;
				createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::TEXTBOX3, { 300, 100 });
			}
			motion.scale = vec2({ INVADER_BB_WIDTH, INVADER_BB_HEIGHT });
			motion.velocity.x = player.curr_speed;
		} else if (action == GLFW_RELEASE && key == GLFW_KEY_D) {
			if (glfwGetKey(window, GLFW_KEY_A) != GLFW_PRESS)
				motion.velocity.x = 0;
		}

		// W Key
		if (action == GLFW_PRESS && key == GLFW_KEY_W
			&& (player.on_ground || WorldSystem::biome == "ocean")) {

			playerEntity = registry.players.entities[0];
			player = registry.players.get(playerEntity);
			motion = registry.motions.get(playerEntity);
			// Tutorial text handling (if applicable)
			if (tutorial && part == 1) {
				std::cout << "jumped" << std::endl;
				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 2;
				createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::TEXTBOX2, { 300, 100 });
			}

			if (motion.velocity.y > 6) {
				return;
			}

			// if(WorldSystem::level == 1){
			// 	ChangeBiome();
			// }
			// Determine left/right input
			bool isRightPressed = (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS);
			bool isLeftPressed = (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS);
			std::cout << "Jump Key Pressed" << std::endl;

			// Apply vertical jump velocity based on biome
			if (WorldSystem::biome == "ocean") {
				motion.velocity.y = -PLAYER_VELOCITY;
			} else {
				motion.velocity.y = -PLAYER_JUMP_VELOCITY;
				player.jump_timer = PLAYER_JUMP_TIMER_SEC;
				player.on_ground = false;
			}
			if (!registry.background.entities.empty()) {
				Entity backgroundEntity = registry.background.entities[0];
				Motion& background_motion = registry.motions.get(backgroundEntity);
				std::cout << "[DEBUG] Background Velocity: (" << background_motion.velocity.x
						  << ", " << background_motion.velocity.y << ")" << std::endl;
			}

			// Apply horizontal movement and adjust scale based on directional input
			if (isRightPressed) {
				motion.velocity.x = PLAYER_VELOCITY;
				motion.scale = vec2({ INVADER_BB_WIDTH, INVADER_BB_HEIGHT });
			} else if (isLeftPressed) {
				// Note: Only the scale is changed when moving left
				motion.scale = vec2({ -INVADER_BB_WIDTH, INVADER_BB_HEIGHT });
			}
		} else if (action == GLFW_RELEASE && key == GLFW_KEY_W && WorldSystem::biome == "ocean") {
			if (glfwGetKey(window, GLFW_KEY_S) != GLFW_PRESS)
				motion.velocity.y = 0;
		}

		if (action == GLFW_PRESS && key == GLFW_KEY_S && WorldSystem::biome == "ocean") {
			Motion& p_motion = registry.motions.get(playerEntity);
			bool isRightPressed = (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS);
			bool isLeftPressed = (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS);
			std::cout << "Jump Key Pressed" << std::endl;
			motion.velocity.y = PLAYER_VELOCITY;

			if (isRightPressed) {
				motion.velocity.x = PLAYER_VELOCITY;
				// motion.velocity.y = PLAYER_JUMP_VELOCITY;
				motion.scale = vec2({ INVADER_BB_WIDTH, INVADER_BB_HEIGHT });
			} else if (isLeftPressed) {
				// motion.velocity.y = PLAYER_JUMP_VELOCITY;
				motion.scale = vec2({ -INVADER_BB_WIDTH, INVADER_BB_HEIGHT });
			}

			player.jump_timer = PLAYER_JUMP_TIMER_SEC;
			player.on_ground = false;
		} else if (action == GLFW_RELEASE && key == GLFW_KEY_S && WorldSystem::biome == "ocean") {
			if (glfwGetKey(window, GLFW_KEY_W) != GLFW_PRESS)
				motion.velocity.y = 0;
		}
	}
	// Space Key
	if (action == GLFW_PRESS && key == GLFW_KEY_SPACE) {
		std::cout << "[DEBUG] Space key pressed" << std::endl;
		if (tutorial) {
			if (part == 11) {
				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 12;
				createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::TEXTBOX6, { 300, 100 });
			} else if (part == 4) {
				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 16;
				createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::TUTORIAL_ENEMY, { 300, 100 });
			} else if (part == 16) {
				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 5;
				createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::RELOAD_TEXT, { 300, 100 });
			}

			else if (part == 6) {

				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);

				part = 7;
				createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::CYBERPUNK, { 300, 100 });
			} else if (part == 7) {

				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 8;
				ChangeBiome("ocean");
				createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::OCEAN, { 300, 100 });
			} else if (part == 8) {

				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 9;
				ChangeBiome("desert");
				createText(renderer, { 200, 700 }, TEXTURE_ASSET_ID::DESERT, { 300, 100 });
			} else if (part == 9) {
				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 10;
				ChangeBiome("cyberpunk");
				createText(renderer, { 800, 770 }, TEXTURE_ASSET_ID::BUFF, { 300, 100 });
			} else if (part == 10) {
				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 15;
				createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::SAVE, { 300, 100 });
			} else if (part == 12) {

				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				part = 13;
				tutorial = false;
				restart_game();
			} else if (part == 14) {

				Entity textbox = registry.textBox.entities[0];
				registry.remove_all_components_of(textbox);
				tutorial = false;
				part = 15;
			}
			// return;
		}

		if (!registry.players.entities.empty()) {
			Entity player = registry.players.entities[0];
			Motion& player_motion = registry.motions.get(player);
			Player& p = registry.players.get(player);

			vec2 bullet_velocity;
			vec2 offset = vec2(0.0f);
			float offsetAmount = 5.0f;

			if (p.ammo > 0) {
				p.ammo--;
				// Shoot based on player direction
				if (player_motion.scale.x < 0) {
					bullet_velocity
						= vec2(-PLAYER_PROJECTILE_SPEED - (p.curr_speed - PLAYER_VELOCITY), 0.0f);
					offset = vec2(-offsetAmount, 0.0f);
				} else {
					bullet_velocity
						= vec2(PLAYER_PROJECTILE_SPEED + (p.curr_speed - PLAYER_VELOCITY), 0.0f);
					offset = vec2(offsetAmount, 0.0f);
				}

				vec2 bullet_size = vec2(10.f, 10.f);
				std::cout << "Attack damage: " << p.attackDamage << std::endl;
				createProjectile(player_motion.position + offset, bullet_size, bullet_velocity, 0,
					false, p.attackDamage);
				Mix_PlayChannel(-1, shoot_sound, 0);
			}
		}
	}

	// R key Reload
	if (action == GLFW_PRESS && key == GLFW_KEY_R) {
		if (tutorial && part == 5) {
			std::cout << "reloaded" << std::endl;
			Entity textbox = registry.textBox.entities[0];
			registry.remove_all_components_of(textbox);
			part = 6;
			createText(renderer, { 400, 700 }, TEXTURE_ASSET_ID::BIOMES, { 300, 100 });
		}
		if (!registry.players.entities.empty()) {
			Entity playerEntity = registry.players.entities[0];
			Player& player = registry.players.get(playerEntity);
			// 1 second cool on reload
			if (player.reloadCooldown <= 0.0f) {
				player.ammo = 5;
				player.reloadCooldown = 1000.0f;
				Mix_PlayChannel(-1, reload_sound, 0);
			}
		}
	}

	if (action == GLFW_PRESS && key == GLFW_KEY_L) {
		// turn on debug mode
		// player takes no damage
		// TODO: add toggle for debug mode
		// make invinciblity infinite
		if (player.invincibility_timer == 0.f) {
			player.invincibility_timer = 999999.f;
		} else {
			player.invincibility_timer = 0.f;
		}
	}
}

void WorldSystem::on_mouse_move(vec2 mouse_position)
{
	// record the current mouse position
	mouse_pos_x = mouse_position.x;
	mouse_pos_y = mouse_position.y;
}

void WorldSystem::on_mouse_button_pressed(int button, int action, int mods)
{
	// on button press
	if (action == GLFW_PRESS) {
		int tile_x = (int)(mouse_pos_x / GRID_CELL_WIDTH_PX);
		int tile_y = (int)(mouse_pos_y / GRID_CELL_HEIGHT_PX);
	}
}

constexpr vec2 LEVEL_MAP[][2] = {
	{ vec2 { 2, 10.5 }, vec2 { 2100, 10 } },
	{ vec2 { 23, 11.7 }, vec2 { 60, 20 } },
	{ vec2 { 19.5, 8.25 }, vec2 { 10, 280 } },
	{ vec2 { 21, 10 }, vec2 { 20, 20 } },
	{ vec2 { 21, 6 }, vec2 { 20, 20 } },
	{ vec2 { 23, 8 }, vec2 { 20, 20 } },
	{ vec2 { 17.5, 6.1 }, vec2 { 10, 200 } },
	{ vec2 { 10.5, 7.8 }, vec2 { 850, 10 } },
	{ vec2 { 0.5, 8.8 }, vec2 { 20, 20 } },
	{ vec2 { 3.5, 4.2 }, vec2 { 10, 300 } },
	{ vec2 { 2, 7.8 }, vec2 { 10, 5 } },
	{ vec2 { 0.5, 6 }, vec2 { 20, 20 } },
	{ vec2 { 2, 4.5 }, vec2 { 10, 5 } },
	{ vec2 { 3, 3 }, vec2 { 10, 5 } },
	{ vec2 { 4.5, 2.5 }, vec2 { 10, 250 } },
	{ vec2 { 20, 4.5 }, vec2 { 410, 10 } },
	{ vec2 { 7, 4.5 }, vec2 { 300, 10 } },
	{ vec2 { 7.5, 6.5 }, vec2 { 300, 10 } },
	{ vec2 { 14.5, 5.5 }, vec2 { 300, 10 } },
	{ vec2 { 15, 3.5 }, vec2 { 300, 10 } },
	{ vec2 { 22.5, 3.3 }, vec2 { 710, 150 } },

};

constexpr vec2 LEVEL_1_ENEMY_DATA[][3] = { { vec2 { 480, 170 }, vec2 { 30, 40 }, vec2 { 120, 70 } },
	{ vec2 { 700, 800 }, vec2 { 30, 0 }, vec2 { 120, 0 } },
	{ vec2 { 550, 590 }, vec2 { 30, 75 }, vec2 { 400, 30 } },
	{ vec2 { 480, 400 }, vec2 { 25, 0 }, vec2 { 130, 0 } },
	{ vec2 { 900, 350 }, vec2 { 25, 0 }, vec2 { 130, 0 } } };

// constexpr vec2 LEVEL_1_ENEMY_DATA_DESERT[][3] = {
// };
constexpr vec2 LEVEL_1_ENEMY_DATA_OCEAN[][3]
	= { { vec2 { 480, 170 }, vec2 { 30, 40 }, vec2 { 120, 70 } },
		  { vec2 { 480, 780 }, vec2 { 30, 0 }, vec2 { 120, 0 } },
		  { vec2 { 700, 800 }, vec2 { 30, 0 }, vec2 { 120, 0 } },
		  { vec2 { 550, 590 }, vec2 { -30, -20 }, vec2 { 400, 30 } },
		  { vec2 { 550, 590 }, vec2 { 30, 75 }, vec2 { 400, 30 } },
		  { vec2 { 480, 400 }, vec2 { 25, 0 }, vec2 { 130, 0 } },
		  { vec2 { 500, 200 }, vec2 { 25, 0 }, vec2 { 130, 0 } },
		  { vec2 { 125, 180 }, vec2 { 0, 20 }, vec2 { 0, 70 } },
		  { vec2 { 900, 350 }, vec2 { 25, 0 }, vec2 { 130, 0 } } };

void WorldSystem::LoadBiome()
{
	env_positions.clear();
	env_sizes.clear();
	float startX = ENV_BLOCK_WIDTH_PX / 2;
	float startY = ENV_BLOCK_WIDTH_PX * 29.5f;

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
	if (WorldSystem::biome == "desert") {

		float startX = 6.5 * ENV_BLOCK_WIDTH_PX;
		float startY = ENV_BLOCK_WIDTH_PX * 30.5;
		int numSteps = 16;

		for (int i = 0; i < numSteps; ++i) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			float xPosition = startX + i * 1 * ENV_BLOCK_WIDTH_PX;
			float yPosition = startY - i * ENV_BLOCK_WIDTH_PX;
			env_positions.push_back({ xPosition, yPosition });
		}

		float lastX = startX + (numSteps - 1) * 1 * ENV_BLOCK_WIDTH_PX;
		float lastY = startY - (numSteps - 1) * ENV_BLOCK_WIDTH_PX;

		for (int i = 0; i < 10; ++i) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			float xPosition = lastX + i * ENV_BLOCK_WIDTH_PX;
			float yPosition = lastY + i * ENV_BLOCK_WIDTH_PX;
			env_positions.push_back({ xPosition, yPosition });
		}

		float upStartX = lastX + 10 * ENV_BLOCK_WIDTH_PX;
		float upStartY = lastY + 10 * ENV_BLOCK_WIDTH_PX;

		for (int i = 0; i < 10; ++i) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			float xPosition = upStartX + i * ENV_BLOCK_WIDTH_PX;
			float yPosition = upStartY - i * ENV_BLOCK_WIDTH_PX;
			env_positions.push_back({ xPosition, yPosition });
		}

		float horizontalStartX = upStartX + 10 * ENV_BLOCK_WIDTH_PX;
		float horizontalY = upStartY - 10 * ENV_BLOCK_WIDTH_PX;

		float targetX = 50 * ENV_BLOCK_WIDTH_PX;
		while (horizontalStartX < targetX) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ horizontalStartX, horizontalY });
			horizontalStartX += ENV_BLOCK_WIDTH_PX;
		}

		horizontalStartX = 44.5 * ENV_BLOCK_WIDTH_PX;
		horizontalY = ENV_BLOCK_WIDTH_PX * 6.5;

		for (int i = 0; i < 6; ++i) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ horizontalStartX + i * ENV_BLOCK_WIDTH_PX, horizontalY });
		}

		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 44.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 10.5 });

		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 46.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 13.5 });

		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 42.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 8.5 });

		Mix_PlayMusic(desert_music, -1);
	}

	else if (WorldSystem::biome == "cyberpunk") {
		// first floor ceiling
		for (float x = startX + 4 * ENV_BLOCK_WIDTH_PX; x <= 1200 / 30.0f * ENV_BLOCK_WIDTH_PX;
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

		Mix_PlayMusic(cyberpunk_music, -1);

	} else if (WorldSystem::biome == "ocean") {
		for (float x = 15.5 * ENV_BLOCK_WIDTH_PX; x <= 20 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 10.5 });
		}
		for (float x = 10.5 * ENV_BLOCK_WIDTH_PX; x <= 15 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 6.5 });
		}
		for (float x = 15.5 * ENV_BLOCK_WIDTH_PX; x <= 20 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 8.5 });
		}
		for (float x = 10.5 * ENV_BLOCK_WIDTH_PX; x <= 25 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 20.5 });
		}
		for (float x = 24.5 * ENV_BLOCK_WIDTH_PX; x <= 30 * ENV_BLOCK_WIDTH_PX;
			x += ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 4.5 });
		}
		for (float y = ENV_BLOCK_WIDTH_PX * 16.5; y >= 12 * ENV_BLOCK_WIDTH_PX;
			y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 36.5, y });
		}
		for (float y = ENV_BLOCK_WIDTH_PX * 20.5; y >= 15 * ENV_BLOCK_WIDTH_PX;
			y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 10.5, y });
		}

		Mix_PlayMusic(underwater_music, -1);
	}
}

void WorldSystem::ChangeBiome(const std::string& new_biome_override)
{
	std::string new_biome = WorldSystem::biome;

	Entity playerEntity = registry.players.entities[0];
	Motion& playerMotion = registry.motions.get(playerEntity);

	if (!new_biome_override.empty()) {
		new_biome = new_biome_override;
	} else if (rand() % 100 < 20) {
		do {
			new_biome = WorldSystem::biomes[rand() % WorldSystem::biomes.size()];
		} while (new_biome == WorldSystem::biome && WorldSystem::biomes.size() > 1);
	}

	if (WorldSystem::biome == "ocean") {
		WorldSystem::playerPosOcean.x = playerMotion.position.x;
		WorldSystem::playerPosOcean.y = playerMotion.position.y;

	} else if (WorldSystem::biome == "cyberpunk") {
		WorldSystem::playerPosCyberpunk.x = playerMotion.position.x;
		WorldSystem::playerPosCyberpunk.y = playerMotion.position.y;

	} else {
		WorldSystem::playerPosDesert.x = playerMotion.position.x;
		WorldSystem::playerPosDesert.y = playerMotion.position.y;
	}

	if (new_biome != WorldSystem::biome) {

		// Instead of remove_all_components_of, destroy the background entities.
		// for (Entity backgroundEntity : registry.background.entities) {
		// 	std::cout << "Destroying background entity" << std::endl;
		// 	registry.remove_all_components_of(backgroundEntity);
		// }
		// registry.background.entities.clear();

		Entity backgroundEntity;
		if (new_biome == "ocean") {
			// backgroundEntity = createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
			playerMotion.position.x = WorldSystem::playerPosOcean.x;
			playerMotion.position.y = WorldSystem::playerPosOcean.y;

		} else if (new_biome == "cyberpunk") {
			// backgroundEntity = createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
			playerMotion.position.x = WorldSystem::playerPosCyberpunk.x;
			playerMotion.position.y = WorldSystem::playerPosCyberpunk.y;

		} else {
			// backgroundEntity = createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
			playerMotion.position.x = WorldSystem::playerPosDesert.x;
			playerMotion.position.y = WorldSystem::playerPosDesert.y;
			// Fix the log message to reflect the desert biome.
		}

		// Set up the new background's motion component
		// Motion& motion = registry.motions.get(backgroundEntity);
		// motion.position = vec2(WINDOW_WIDTH_PX / 2, WINDOW_HEIGHT_PX / 2);
		// motion.scale = vec2(WINDOW_WIDTH_PX, WINDOW_HEIGHT_PX);
		// motion.velocity = vec2(0, 0);
		// motion.angle = 0.f;
		// std::cout << "Background Entity Created - "
		// 		  << "Position: (" << motion.position.x << ", " << motion.position.y << "), "
		// 		  << "Scale: (" << motion.scale.x << ", " << motion.scale.y << "), "
		// 		  << "Velocity: (" << motion.velocity.x << ", " << motion.velocity.y << ")"
		// 		  << std::endl;
		WorldSystem::biome = new_biome;
		for (Entity p : registry.projectiles.entities) {
			registry.remove_all_components_of(p);
		}
		playerMotion.velocity.x = 0;
		playerMotion.velocity.y = 0;
	}
	LoadBiome();
}

void WorldSystem::LoadLevel1()
{
	int columns = WINDOW_WIDTH_PX / ENV_BLOCK_WIDTH_PX; // 1200 / 60 = 20
	int rows = WINDOW_HEIGHT_PX / ENV_BLOCK_HEIGHT_PX; // 720 / 60 = 12
	// createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
	//  ceiling
	//  for (int x = 0; x < columns; x++) {
	//  	createEnvironmentCell(vec2(x, 0));
	//  }

	// // ground
	// for (int x = 0; x < columns; x++) {
	// 	createEnvironmentCell(vec2(x, rows - 1));
	// }

	// wall
	// for (int y = 0; y < rows; y++) {
	// 	createEnvironmentCell(vec2(0, y)); // left
	// 	createEnvironmentCell(vec2(columns - 1, y)); // right
	// }
	LoadBiome();
	// create enemy
	for (const auto& data : LEVEL_1_ENEMY_DATA) {
		// Randomness for item effect
		std::random_device rd;
		std::mt19937 gen(rd());
		std::uniform_int_distribution<> distr(0, 1);
		int randomNum = distr(gen);
		createEnemy(renderer, data[0], data[1], data[2], false, (ENEMY_TYPE)randomNum, "cyberpunk");
	}

	// for (const auto& data : LEVEL_1_ENEMY_DATA_DESERT) {
	// 	// Randomness for item effect
	// 	std::random_device rd;
	// 	std::mt19937 gen(rd());
	// 	std::uniform_int_distribution<> distr(0, 1);
	// 	int randomNum = distr(gen);
	// 	createEnemy(renderer, data[0], data[1], data[2], false, (ENEMY_TYPE)1, "desert");
	// }

	for (const auto& data : LEVEL_1_ENEMY_DATA_OCEAN) {
		// Randomness for item effect
		std::random_device rd;
		std::mt19937 gen(rd());
		std::uniform_int_distribution<> distr(0, 1);
		int randomNum = distr(gen);
		createEnemy(renderer, data[0], data[1], data[2], false, (ENEMY_TYPE)randomNum, "ocean");
	}

	// for (const auto& data : LEVEL_MAP) {
	// 	std::cout << "MADEEEEE" << std::endl;
	// 	createEnvironmentCell(data[0], data[1]);
	// }

	createEnemy(renderer, vec2 { 600, 200 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
		ENEMY_TYPE::Ranged, "cyberpunk");

	createEnemy(renderer, vec2 { 900, 200 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
		ENEMY_TYPE::Melee, "desert");

	createEnemy(renderer, vec2 { 1100, 200 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
		ENEMY_TYPE::Melee, "desert");

	createItem(vec2 { 270, 180 });
	createItem(vec2 { 600, 800 });
	createGoalDoor(renderer, vec2 { 1450, 105 }, vec2 { 100, 150 });

	// Spawn Player
	Entity player_entity = createPlayer(renderer, PLAYER_STARTING_POS, PLAYER_HEALTH);

	Mix_PlayMusic(cyberpunk_music, -1);
}

void WorldSystem::LoadLevel2(int player_health)
{
	WorldSystem::biome = "desert";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
	float startX = ENV_BLOCK_WIDTH_PX / 2;
	float startY = ENV_BLOCK_WIDTH_PX * 29.5f;

	createKey(vec2 { startX + 50, startY - 50 });

	// floor 1
	for (float x = startX; x <= 10 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	// floor 2
	for (float x = startX + (15 * ENV_BLOCK_WIDTH_PX);
		x <= 10 * ENV_BLOCK_WIDTH_PX + (10 * ENV_BLOCK_WIDTH_PX); x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY - 100 });
	}

	// floor 3
	for (float x = startX + (25 * ENV_BLOCK_WIDTH_PX);
		x <= 10 * ENV_BLOCK_WIDTH_PX + (25 * ENV_BLOCK_WIDTH_PX); x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY - 200 });
	}

	createKey(vec2 { 10 * ENV_BLOCK_WIDTH_PX + (25 * ENV_BLOCK_WIDTH_PX), startY - 250 });

	// floor 4
	for (float x = startX + (15 * ENV_BLOCK_WIDTH_PX);
		x <= 10 * ENV_BLOCK_WIDTH_PX + (10 * ENV_BLOCK_WIDTH_PX); x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY - 300 });
	}

	createKey(vec2 { startX + 50, startY - 500 });

	// floor 5
	for (float x = startX; x <= 10 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY - 400 });
	}

	for (float x = startX + (25 * ENV_BLOCK_WIDTH_PX);
		x <= 10 * ENV_BLOCK_WIDTH_PX + (25 * ENV_BLOCK_WIDTH_PX); x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY - 400 });
	}

	// floor 2

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ startX + (15 * ENV_BLOCK_WIDTH_PX), startY - 500 });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ startX + (18 * ENV_BLOCK_WIDTH_PX), startY - 550 });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ startX + (24 * ENV_BLOCK_WIDTH_PX), startY - 570 });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ startX + (30 * ENV_BLOCK_WIDTH_PX), startY - 570 });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ startX + (37 * ENV_BLOCK_WIDTH_PX), startY - 570 });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ startX + (45 * ENV_BLOCK_WIDTH_PX), startY - 570 });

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

	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	createEnemy(renderer, vec2 { 1200, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
		ENEMY_TYPE::None, "desert");
	// TODO: Balance the game and determine the number of enemies
	createEnemy(renderer, vec2 { 300, 400 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true, ENEMY_TYPE::None,
		"desert");
	createEnemy(renderer, vec2 { 800, 500 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true, ENEMY_TYPE::None,
		"desert");

	createHealthPack(vec2 { 200, 800 });
	createGoalDoor(renderer, vec2 { 1450, 105 }, vec2 { 100, 150 });

	Entity player_entity = createPlayer(renderer, PLAYER_STARTING_POS, player_health);

	Mix_PlayMusic(desert_music, -1);
}

void WorldSystem::LoadLevel3(int player_health)
{
	WorldSystem::biome = "ocean";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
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

	for (float x = startX; x <= 1200 / 30.0f * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 21.5 });
	}

	// first floor wall
	for (float y = ENV_BLOCK_WIDTH_PX * 21.5; y >= 10 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 42, y });
	}

	// third floor floor
	for (float x = 34.5 * ENV_BLOCK_WIDTH_PX; x <= 1500 / 30.0f * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 6.5 });
	}

	for (float x = 10.5 * ENV_BLOCK_WIDTH_PX; x <= 16 * ENV_BLOCK_WIDTH_PX;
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

	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	createEnemy(renderer, vec2 { 1200, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
		ENEMY_TYPE::None, "ocean");
	// TODO: Balance the game and determine the number of enemies
	createEnemy(renderer, vec2 { 300, 400 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true, ENEMY_TYPE::None,
		"ocean");
	createEnemy(renderer, vec2 { 800, 500 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true, ENEMY_TYPE::None,
		"ocean");

	createGoalDoor(renderer, vec2 { 1450, 105 }, vec2 { 100, 150 });

	createKey(vec2 { 1400, 300 });

	createKey(vec2 { 150, 100 });

	createKey(vec2 { 800, 250 });

	createHealthPack(vec2 { 200, 800 });

	Entity player_entity = createPlayer(renderer, PLAYER_STARTING_POS, player_health);

	Mix_PlayMusic(underwater_music, -1);
}

void WorldSystem::LoadLevel4(int player_health)
{
	WorldSystem::biome = "cyberpunk";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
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

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 7.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 26.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 7.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 27.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 7.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 28.5 });

	for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 26 });
	}

	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	createEnemy(renderer, vec2 { 1200, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
		ENEMY_TYPE::None, "cyberpunk");
	// TODO: Balance the game and determine the number of enemies
	createEnemy(renderer, vec2 { 300, 400 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true, ENEMY_TYPE::None,
		"cyberpunk");
	createEnemy(renderer, vec2 { 800, 500 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true, ENEMY_TYPE::None,
		"cyberpunk");
	createBoss(renderer, vec2 { 1000, 840 }, vec2 { 30, 40 }, true);
	Mix_PlayMusic(boss_music, -1);

	createHealthPack(vec2 { 200, 800 });

	Entity player_entity = createPlayer(renderer, PLAYER_STARTING_POS, player_health);
}

// Placeholder for now
void WorldSystem::LoadLevel5(int player_health)
{
	WorldSystem::biome = "cyberpunk";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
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

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 7.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 26.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 7.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 27.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 7.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 28.5 });

	for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 26 });
	}

	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	createEnemy(renderer, vec2 { 1200, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
		ENEMY_TYPE::None, "cyberpunk");
	// TODO: Balance the game and determine the number of enemies
	createEnemy(renderer, vec2 { 300, 400 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true, ENEMY_TYPE::None,
		"cyberpunk");
	createEnemy(renderer, vec2 { 800, 500 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true, ENEMY_TYPE::None,
		"cyberpunk");
	createBoss(renderer, vec2 { 1000, 840 }, vec2 { 30, 40 }, true);

	Entity player_entity = createPlayer(renderer, PLAYER_STARTING_POS, player_health);
}

void WorldSystem::LoadLevel6(int player_health)
{
	WorldSystem::biome = "cyberpunk";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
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

	for (float x = startX; x <= 1300 / 30.0f * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 21.5 });
	}

	// first floor wall
	for (float y = ENV_BLOCK_WIDTH_PX * 21.5; y >= 10 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 42, y });
	}

	// third floor floor
	for (float x = 34.5 * ENV_BLOCK_WIDTH_PX; x <= 1500 / 30.0f * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 6.5 });
	}

	for (float x = 10.5 * ENV_BLOCK_WIDTH_PX; x <= 16 * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 6.5 });
	}

	// third floor wall

	for (float y = ENV_BLOCK_WIDTH_PX * 17.5; y >= 3 * ENV_BLOCK_WIDTH_PX;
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
	for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 36 * ENV_BLOCK_WIDTH_PX;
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

	for (float x = 17.5 * ENV_BLOCK_WIDTH_PX; x <= 24 * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 10.5 });
	}

	for (float x = 24.5 * ENV_BLOCK_WIDTH_PX; x <= 30 * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 4.5 });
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
	env_positions.push_back({ 45.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 15.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 43.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 13.5 });

	// second floor jumps
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 6.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 17.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 3.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 13.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 1.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 10.5 });
	env_positions.push_back({ 4.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 8.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 6.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 5.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 38.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 15.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 40.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 13.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	createEnemy(renderer, vec2 { 1200, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
		ENEMY_TYPE::None, "cyberpunk");
	float minX = ENV_BLOCK_WIDTH_PX;
	float maxX = 1500 - ENV_BLOCK_WIDTH_PX;
	float minY = ENV_BLOCK_WIDTH_PX;
	float maxY = 900 - ENV_BLOCK_WIDTH_PX;

	for (int i = 0; i < 5; i++) {
		vec2 spawn_pos;
		bool valid_position = false;

		while (!valid_position) {
			spawn_pos.x = minX + static_cast<float>(rand() % static_cast<int>(maxX - minX));
			spawn_pos.y = minY + static_cast<float>(rand() % static_cast<int>(maxY - minY));

			valid_position = true;
			for (size_t j = 0; j < env_positions.size(); j++) {
				vec2 block_pos = env_positions[j];
				vec2 block_size = env_sizes[j];
				if (abs(spawn_pos.x - block_pos.x) < block_size.x
					&& abs(spawn_pos.y - block_pos.y) < block_size.y) {
					valid_position = false;
					break;
				}
			}
		}

		bool ranged = rand() % 2 == 0;
		ENEMY_TYPE type = ranged ? ENEMY_TYPE::Ranged : ENEMY_TYPE::Melee;

		createEnemy(
			renderer, spawn_pos, vec2 { 30, 40 }, vec2 { 0, 0 }, false, type, WorldSystem::biome);
	}

	createHealthPack(vec2 { 200, 800 });
	createGoalDoor(renderer, vec2 { 100, 750 }, vec2 { 100, 150 }, 180);
	Entity player_entity = createPlayer(renderer, { 1450, 100 }, player_health);
}

void WorldSystem::LoadLevel7(int player_health)
{
	WorldSystem::biome = "desert";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
	float startX = ENV_BLOCK_WIDTH_PX / 2;
	float startY = ENV_BLOCK_WIDTH_PX * 5.5f;
	for (float x = startX; x <= 5.5 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 29.5f;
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

	startY = ENV_BLOCK_WIDTH_PX * 10.5f;
	startX = ENV_BLOCK_WIDTH_PX * 6.5;
	for (float x = startX; x <= 8.5 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 15.5f;
	startX = ENV_BLOCK_WIDTH_PX * 1.5;
	for (float x = startX; x <= 2.5 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}
	startY = ENV_BLOCK_WIDTH_PX * 18.5f;
	startX = ENV_BLOCK_WIDTH_PX * 3.5;
	for (float x = startX; x <= 4.5 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}
	startY = ENV_BLOCK_WIDTH_PX * 18.5f;
	startX = ENV_BLOCK_WIDTH_PX * 8.5;
	for (float x = startX; x <= 9 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}
	startY = ENV_BLOCK_WIDTH_PX * 20.5f;
	startX = ENV_BLOCK_WIDTH_PX * 13.5;
	for (float x = startX; x <= 14 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 17.5f;
	startX = ENV_BLOCK_WIDTH_PX * 19.5;
	for (float x = startX; x <= 20 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 20.5f;
	startX = ENV_BLOCK_WIDTH_PX * 23.5;
	for (float x = startX; x <= 24 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 24.5f;
	startX = ENV_BLOCK_WIDTH_PX * 26.5;
	for (float x = startX; x <= 27 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 24.5f;
	startX = ENV_BLOCK_WIDTH_PX * 29.5;
	for (float x = startX; x <= 30 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 24.5f;
	startX = ENV_BLOCK_WIDTH_PX * 32.5;
	for (float x = startX; x <= 33 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 24.5f;
	startX = ENV_BLOCK_WIDTH_PX * 35.5;
	for (float x = startX; x <= 36 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 24.5f;
	startX = ENV_BLOCK_WIDTH_PX * 39.5;
	for (float x = startX; x <= 40 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	startY = ENV_BLOCK_WIDTH_PX * 29.5f;
	startX = ENV_BLOCK_WIDTH_PX * 46.5;
	for (float x = startX; x <= 52 * ENV_BLOCK_WIDTH_PX; x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, startY });
	}

	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	// createEnemy(renderer, vec2 { 1200, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
	// 	ENEMY_TYPE::None, "desert");
	// // TODO: Balance the game and determine the number of enemies
	// createEnemy(renderer, vec2 { 300, 400 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
	// ENEMY_TYPE::None, 	"desert"); createEnemy(renderer, vec2 { 800, 500 }, vec2 { 30, 40 },
	// vec2 { 0, 0 }, true, ENEMY_TYPE::None, 	"desert");

	// 	createEnemy(renderer, vec2 { 1000, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
	// 		ENEMY_TYPE::None, "desert");
	// 	// TODO: Balance the game and determine the number of enemies
	// 	createEnemy(renderer, vec2 { 200, 400 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
	// ENEMY_TYPE::None, 		"desert"); 	createEnemy(renderer, vec2 { 300, 500 }, vec2 { 30, 40
	// }, vec2 { 0, 0 }, true, ENEMY_TYPE::None, 		"desert");

	createGoalDoor(renderer, vec2 { 1450, 750 }, vec2 { 100, 150 });

	// createKey(vec2 { 1400, 300 });

	// createKey(vec2 { 150, 100 });

	// createKey(vec2 { 800, 250 });

	// createHealthPack(vec2 { 200, 800 });

	Entity player_entity = createPlayer(renderer, { 100, 100 }, player_health);
}

void WorldSystem::LoadLevel8(int player_health)
{
	WorldSystem::biome = "ocean";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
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

	// second floor wall
	for (float y = ENV_BLOCK_WIDTH_PX * 26.5; y >= 0 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 36.5, y });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 29.5; y >= 3 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 26.5, y });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 26.5; y >= 0 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 16.5, y });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 29.5; y >= 3 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 10.5, y });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 26.5; y >= 0 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 6.5, y });
	}

	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	float minX = ENV_BLOCK_WIDTH_PX;
	float maxX = 1500 - ENV_BLOCK_WIDTH_PX;
	float minY = ENV_BLOCK_WIDTH_PX;
	float maxY = 900 - ENV_BLOCK_WIDTH_PX;

	for (int i = 0; i < 5; i++) {
		vec2 spawn_pos;
		bool valid_position = false;

		while (!valid_position) {
			spawn_pos.x = minX + static_cast<float>(rand() % static_cast<int>(maxX - minX));
			spawn_pos.y = minY + static_cast<float>(rand() % static_cast<int>(maxY - minY));

			valid_position = true;
			for (size_t j = 0; j < env_positions.size(); j++) {
				vec2 block_pos = env_positions[j];
				vec2 block_size = env_sizes[j];
				if (abs(spawn_pos.x - block_pos.x) < block_size.x
					&& abs(spawn_pos.y - block_pos.y) < block_size.y) {
					valid_position = false;
					break;
				}
			}
		}

		bool ranged = rand() % 2 == 0;
		ENEMY_TYPE type = ranged ? ENEMY_TYPE::Ranged : ENEMY_TYPE::Melee;

		createEnemy(
			renderer, spawn_pos, vec2 { 30, 40 }, vec2 { 0, 0 }, false, type, WorldSystem::biome);
	}

	createGoalDoor(renderer, vec2 { 100, 100 }, vec2 { 150, 100 }, 90);

	createHealthPack(vec2 { 200, 800 });

	Entity player_entity = createPlayer(renderer, { 1450, 100 }, player_health);
}

void WorldSystem::LoadLevel9(int player_health)
{
	WorldSystem::biome = "cyberpunk";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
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

	for (float y = ENV_BLOCK_WIDTH_PX * 29.5; y >= 5 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 36.5, y });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 26.5; y >= 0 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 29.5, y });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 29.5; y >= 6 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 16.5, y });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 26.5; y >= 0 * ENV_BLOCK_WIDTH_PX;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ ENV_BLOCK_WIDTH_PX * 10.5, y });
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
	env_positions.push_back({ 45.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 15.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 43.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 13.5 });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 48.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 11.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 45.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 9.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 44.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 7.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 40.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 5.5 });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 28.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 21.5f });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 24.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 26.5f });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 26.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 24.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 25.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 19.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 23.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 17.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 22.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 15.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 20.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 13.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 19.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 11.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 17.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 9.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 16.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 6.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 36.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 26.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 35.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 23.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 34.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 20.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 33.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 17.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 32.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 14.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 31.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 11.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 30.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 8.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 29.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 5.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 33.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 28.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 9.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 26.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 8.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 23.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 7.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 20.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 6.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 17.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 5.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 14.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 4.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 11.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 3.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 8.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 2.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 5.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 15.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 26.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 14.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 23.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 15.0f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 20.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 13.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 17.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 14.0f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 14.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 12.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 11.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 13.0f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 8.5f });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 11.5f * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 5.5f });

	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	createEnemy(renderer, vec2 { 1200, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
		ENEMY_TYPE::None, "cyberpunk");

	createHealthPack(vec2 { 200, 800 });
	createGoalDoor(renderer, vec2 { 100, 100 }, vec2 { 150, 100 }, 270);
	Entity player_entity = createPlayer(renderer, { 1450, 700 }, player_health);
	float minX = ENV_BLOCK_WIDTH_PX;
	float maxX = 1500 - ENV_BLOCK_WIDTH_PX;
	float minY = ENV_BLOCK_WIDTH_PX;
	float maxY = 900 - ENV_BLOCK_WIDTH_PX;

	for (int i = 0; i < 5; i++) {
		vec2 spawn_pos;
		bool valid_position = false;

		while (!valid_position) {
			spawn_pos.x = minX + static_cast<float>(rand() % static_cast<int>(maxX - minX));
			spawn_pos.y = minY + static_cast<float>(rand() % static_cast<int>(maxY - minY));

			valid_position = true;
			for (size_t j = 0; j < env_positions.size(); j++) {
				vec2 block_pos = env_positions[j];
				vec2 block_size = env_sizes[j];
				if (abs(spawn_pos.x - block_pos.x) < block_size.x
					&& abs(spawn_pos.y - block_pos.y) < block_size.y) {
					valid_position = false;
					break;
				}
			}
		}

		bool ranged = rand() % 2 == 0;
		ENEMY_TYPE type = ranged ? ENEMY_TYPE::Ranged : ENEMY_TYPE::Melee;

		createEnemy(
			renderer, spawn_pos, vec2 { 30, 40 }, vec2 { 0, 0 }, false, type, WorldSystem::biome);
	}
}

void WorldSystem::LoadLevel10(int player_health)
{
	WorldSystem::biome = "desert";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
	float startX = ENV_BLOCK_WIDTH_PX / 2;
	float startY = ENV_BLOCK_WIDTH_PX * 29.5f;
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

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 3.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 26.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 9.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 24.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 15.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 22.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 21.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 20.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 27.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 18.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 33.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 16.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 39.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 14.5 });

	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 21.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 8.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 27.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 10.5 });
	env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
	env_positions.push_back({ 33.5 * ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX * 12.5 });

	for (float x = 27.5 * ENV_BLOCK_WIDTH_PX; x <= 50 * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 6.5 });
	}

	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	// createEnemy(renderer, vec2 { 1200, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
	// 	ENEMY_TYPE::None, "desert");
	// // TODO: Balance the game and determine the number of enemies
	// createEnemy(renderer, vec2 { 300, 400 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
	// ENEMY_TYPE::None, 	"desert"); createEnemy(renderer, vec2 { 800, 500 }, vec2 { 30, 40 },
	// vec2 { 0, 0 }, true, ENEMY_TYPE::None, 	"desert");

	// 	createEnemy(renderer, vec2 { 1000, 700 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
	// 		ENEMY_TYPE::None, "desert");
	// 	// TODO: Balance the game and determine the number of enemies
	// 	createEnemy(renderer, vec2 { 200, 400 }, vec2 { 30, 40 }, vec2 { 0, 0 }, true,
	// ENEMY_TYPE::None, 		"desert"); 	createEnemy(renderer, vec2 { 300, 500 }, vec2 { 30, 40
	// }, vec2 { 0, 0 }, true, ENEMY_TYPE::None, 		"desert");

	createGoalDoor(renderer, vec2 { 1455, 100 }, vec2 { 100, 150 });

	// createKey(vec2 { 1400, 300 });

	// createKey(vec2 { 150, 100 });

	// createKey(vec2 { 800, 250 });

	// createHealthPack(vec2 { 200, 800 });

	Entity player_entity = createPlayer(renderer, { 100, 700 }, player_health);
}

void WorldSystem::LoadLevel11(int player_health)
{
	WorldSystem::biome = "ocean";
	if (registry.background.entities.size() == 0) {
		createBackground(renderer, TEXTURE_ASSET_ID::CYBERPUNK_BG2);
		createBackground(renderer, TEXTURE_ASSET_ID::UNDERWATER_BG);
		createBackground(renderer, TEXTURE_ASSET_ID::DESERT_BG);
	}
	env_positions.clear();
	env_sizes.clear();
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

	for (float y = ENV_BLOCK_WIDTH_PX * 29.5f; y >= ENV_BLOCK_WIDTH_PX * 20.5f;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 47.5f * ENV_BLOCK_WIDTH_PX, y });
	}

	for (float x = 47.5f * ENV_BLOCK_WIDTH_PX; x >= 40.5f * ENV_BLOCK_WIDTH_PX;
		x -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 20.5f });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 20.5f; y >= ENV_BLOCK_WIDTH_PX * 14.5f;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 40.5f * ENV_BLOCK_WIDTH_PX, y });
	}

	for (float x = 40.5f * ENV_BLOCK_WIDTH_PX; x >= 35.5f * ENV_BLOCK_WIDTH_PX;
		x -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 14.5f });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 14.5f; y >= ENV_BLOCK_WIDTH_PX * 8.5f;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 35.5f * ENV_BLOCK_WIDTH_PX, y });
	}

	for (float x = 35.5f * ENV_BLOCK_WIDTH_PX; x >= 30.5f * ENV_BLOCK_WIDTH_PX;
		x -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 8.5f });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 8.5f; y >= ENV_BLOCK_WIDTH_PX * 5.5f;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 30.5f * ENV_BLOCK_WIDTH_PX, y });
	}

	for (float x = 30.5f * ENV_BLOCK_WIDTH_PX; x >= 3.5f * ENV_BLOCK_WIDTH_PX;
		x -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 5.5f });
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 5.5f; y <= ENV_BLOCK_WIDTH_PX * 14.5f;
		y += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 6.5f * ENV_BLOCK_WIDTH_PX, y });
	}

	for (float x = 6.5f * ENV_BLOCK_WIDTH_PX; x <= 15.5f * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		if (x != 10.5f * ENV_BLOCK_WIDTH_PX && x != 11.5f * ENV_BLOCK_WIDTH_PX) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 14.5f });
		}
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 14.5f; y <= ENV_BLOCK_WIDTH_PX * 23.5f;
		y += ENV_BLOCK_WIDTH_PX * 1.0f) {
		if (y != ENV_BLOCK_WIDTH_PX * 18.5f && y != ENV_BLOCK_WIDTH_PX * 19.5f) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ 15.5f * ENV_BLOCK_WIDTH_PX, y });
		}
	}

	for (float x = 15.5f * ENV_BLOCK_WIDTH_PX; x <= 24.5f * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		if (x != 20.5f * ENV_BLOCK_WIDTH_PX && x != 21.5f * ENV_BLOCK_WIDTH_PX) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 23.5f });
		}
	}

	for (float y = ENV_BLOCK_WIDTH_PX * 29.5f; y >= ENV_BLOCK_WIDTH_PX * 8.5f;
		y -= ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ 24.5f * ENV_BLOCK_WIDTH_PX, y });
	}

	for (float x = 18.5f * ENV_BLOCK_WIDTH_PX; x <= 24.5f * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		if (x != 21.5f * ENV_BLOCK_WIDTH_PX && x != 22.5f * ENV_BLOCK_WIDTH_PX) {
			env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
			env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 14.5f });
		}
	}

	for (float x = 24.5f * ENV_BLOCK_WIDTH_PX; x <= 47.5f * ENV_BLOCK_WIDTH_PX;
		x += ENV_BLOCK_WIDTH_PX * 1.0f) {
		env_sizes.push_back({ ENV_BLOCK_WIDTH_PX, ENV_BLOCK_WIDTH_PX });
		env_positions.push_back({ x, ENV_BLOCK_WIDTH_PX * 26.5f });
	}

	// for (float x = 7.5 * ENV_BLOCK_WIDTH_PX; x <= 10 * ENV_BLOCK_WIDTH_PX; x +=
	// ENV_BLOCK_WIDTH_PX * 1.0f) { 	env_sizes.push_back({ENV_BLOCK_WIDTH_PX,
	// ENV_BLOCK_WIDTH_PX}); 	env_positions.push_back({x, ENV_BLOCK_WIDTH_PX * 26});
	// }
	float minX = ENV_BLOCK_WIDTH_PX;
	float maxX = 1500 - ENV_BLOCK_WIDTH_PX;
	float minY = ENV_BLOCK_WIDTH_PX;
	float maxY = 900 - ENV_BLOCK_WIDTH_PX;

	for (int i = 0; i < 5; i++) {
		vec2 spawn_pos;
		bool valid_position = false;

		while (!valid_position) {
			spawn_pos.x = minX + static_cast<float>(rand() % static_cast<int>(maxX - minX));
			spawn_pos.y = minY + static_cast<float>(rand() % static_cast<int>(maxY - minY));

			valid_position = true;
			for (size_t j = 0; j < env_positions.size(); j++) {
				vec2 block_pos = env_positions[j];
				vec2 block_size = env_sizes[j];
				if (abs(spawn_pos.x - block_pos.x) < block_size.x
					&& abs(spawn_pos.y - block_pos.y) < block_size.y) {
					valid_position = false;
					break;
				}
			}
		}

		bool ranged = rand() % 2 == 0;
		ENEMY_TYPE type = ranged ? ENEMY_TYPE::Ranged : ENEMY_TYPE::Melee;

		createEnemy(
			renderer, spawn_pos, vec2 { 100, 40 }, vec2 { 0, 0 }, false, type, WorldSystem::biome);
	}

	createGoalDoor(renderer, vec2 { 1300, 700 }, vec2 { 100, 150 });

	createHealthPack(vec2 { 200, 800 });

	Entity player_entity = createPlayer(renderer, { 1450, 750 }, player_health);
}