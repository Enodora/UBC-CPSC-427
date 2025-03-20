#pragma once
#include "world_system.hpp"
#include <string>

class SaveLoadSystem {
public:
	// returns the save file path (static function)
	static std::string getSaveFilePath();

	// save the current game state to the specified file
	bool saveState(const std::string& filename, const WorldSystem& world);
	// load game state from the specified file and restore it to world
	bool loadState(const std::string& filename, WorldSystem& world);
};
