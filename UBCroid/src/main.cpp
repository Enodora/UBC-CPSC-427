#define GL3W_IMPLEMENTATION
#include <gl3w.h>

// stdlib
#include <chrono>
#include <fstream>
#include <iostream>

// internal
#include "SaveLoadSystem.hpp"
#include "ai_system.hpp"
#include "animation_system.hpp"
#include "bubble_system.hpp"
#include "enemy_pathing_system.hpp"
#include "physics_system.hpp"
#include "render_system.hpp"
#include "world_system.hpp"

using Clock = std::chrono::high_resolution_clock;

// Entry point
int main()
{
	// global systems
	AISystem ai_system;
	WorldSystem world_system;
	RenderSystem renderer_system;
	PhysicsSystem physics_system;
	EnemyPathFindingSystem enemy_pathing_system;
	AnimationSystem animation_system;
	BubbleSystem bubble_system;

	// initialize window
	GLFWwindow* window = world_system.create_window();
	if (!window) {
		// Time to read the error message
		std::cerr << "ERROR: Failed to create window. Press any key to exit" << std::endl;
		getchar();
		return EXIT_FAILURE;
	}

	if (!world_system.start_and_load_sounds()) {
		std::cerr << "ERROR: Failed to start or load sounds." << std::endl;
	}

	// Initialize OpenGL
	renderer_system.init(window);

	// get SaveLoadSystem path
	std::string saveFilePath = SaveLoadSystem::getSaveFilePath();
	std::ifstream saveFile(saveFilePath);

	if (saveFile.good()) {
		// save file exists -> Load flow
		std::cout << "Save data exists, attempting to load." << std::endl;
		// Initialize with loadSaved = true (restart_game() won't be called)
		world_system.init(&renderer_system, true);

		// actual loading
		SaveLoadSystem saveLoad;
		if (saveLoad.loadState(saveFilePath, world_system)) {
			std::cout << "Save data loaded successfully." << std::endl;
		} else {
			std::cerr << "Failed to load save data, starting new game." << std::endl;
			// load failed -> Start new game
			world_system.init(&renderer_system, false);
		}
	} else {
		// no save file -> New game
		std::cout << "No save data exists, starting new game." << std::endl;
		world_system.init(&renderer_system, false);
	}

	// game loop
	auto t = Clock::now();
	while (!world_system.is_over()) {
        // processes system messages, if this wasn't present the window would become
		// unresponsive
		glfwPollEvents();
		// calculate elapsed times in milliseconds from the previous iteration
        auto now = Clock::now();
		elapsed_ms = (float)(std::chrono::duration_cast<std::chrono::microseconds>(now - t)).count()
			/ 1000.f;
		t = now;
		accumulated_ms += elapsed_ms;

		// CK: be mindful of the order of your systems and rearrange this list only
		// if necessary
		world_system.step();
		ai_system.step();
		bubble_system.step(elapsed_ms);
		physics_system.step(world_system.env_positions, world_system.env_sizes);
		physics_system.handleStaticCollisions();
		world_system.handle_collisions();
		enemy_pathing_system.step(world_system.env_positions, world_system.env_sizes);
		animation_system.step(elapsed_ms);
		renderer_system.draw(world_system.env_positions, world_system.env_sizes,
			world_system.levelIndex, world_system.biome, elapsed_ms);
	}

	return EXIT_SUCCESS;
}