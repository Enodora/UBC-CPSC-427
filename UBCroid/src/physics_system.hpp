#pragma once

#include "common.hpp"
#include "tinyECS/components.hpp"
#include "tinyECS/registry.hpp"
#include "world_system.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include "world_system.hpp"

// A simple physics system that moves rigid bodies and checks for collision
class PhysicsSystem

{
public:
	void step(std::vector<vec2> env_positions, std::vector<vec2> env_sizes);

	void handleStaticCollisions();

	PhysicsSystem() { }
};