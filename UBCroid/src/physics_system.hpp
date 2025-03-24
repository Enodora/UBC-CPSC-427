#pragma once

#include "common.hpp"
#include "tinyECS/components.hpp"
#include "tinyECS/registry.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include "world_system.hpp"

// A simple physics system that moves rigid bodies and checks for collision
class PhysicsSystem

{
public:
	void step(std::vector<vec2> env_positions, std::vector<vec2> env_sizes);

	void handleStaticCollisions();

	PhysicsSystem() { }

	float cross(const vec2& a, const vec2& b);
	void projectTriangle(
		const std::array<vec2, 3>& triangle, const vec2& axis, float& min, float& max);
	void projectAABB(
		const vec2& aabbMin, const vec2& aabbMax, const vec2& axis, float& min, float& max);
	bool overlap(float min1, float max1, float min2, float max2);
	bool triangleAABBIntersects(
		const std::array<vec2, 3>& triangle, const vec2& aabbMin, const vec2& aabbMax);
	vec2 transformVertex(const vec2& vertex, const Motion& motion);
	bool meshSpriteCollides(const Mesh& mesh, const Motion& meshMotion, const Motion& spriteMotion);
};