#include <iostream>
#include "ai_system.hpp"
#include "world_init.hpp"

void AISystem::step()
{

	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// !!! TODO A1: scan for invaders and shoot at them
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// invader detection system for enemies
	// - for each tower, scan its row:
	//   - if an invader is detected and the tower's shooting timer has expired,
	//     then shoot (create a projectile) and reset the tower's shot timer
	for (const Entity &tower_entity : registry.enemies.entities)
	{
	}
}