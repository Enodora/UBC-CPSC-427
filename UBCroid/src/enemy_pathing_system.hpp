#pragma once

#include "common.hpp"
#include "render_system.hpp"
#include "tinyECS/registry.hpp"

class EnemyPathFindingSystem {
public:
	void step(std::vector<vec2> env_positions,std::vector<vec2> env_sizes);
};