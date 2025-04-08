#pragma once
#include <vector>

#include "components.hpp"
#include "tiny_ecs.hpp"

class ECSRegistry {
	// callbacks to remove a particular or all entities in the system
	std::vector<ContainerInterface*> registry_list;

public:
	// Manually created list of all components this game has
	// TODO: A1 add a LightUp component
	ComponentContainer<Motion> motions;
	ComponentContainer<Collision> collisions;
	ComponentContainer<Player> players;
	ComponentContainer<Mesh*> meshPtrs;
	ComponentContainer<RenderRequest> renderRequests;
	ComponentContainer<ScreenState> screenStates;
	ComponentContainer<DebugComponent> debugComponents;
	ComponentContainer<Deadly> deadlyComponents;
	ComponentContainer<Eatable> eatableComponents;
	ComponentContainer<Playable> playableComponents;
	ComponentContainer<vec3> colors;
	// IMPORTANT: Add any new CC's below to the registry_list
	ComponentContainer<Enemy> enemies;
	ComponentContainer<Item> items;
	ComponentContainer<Projectile> projectiles;
	ComponentContainer<Environment> environments;
	ComponentContainer<GoalDoor> goalDoors;
	ComponentContainer<Animation> animations;
	ComponentContainer<TextBox> textBox;
	ComponentContainer<Boss> bosses;
	ComponentContainer<Bubble> bubbles;
	ComponentContainer<Background> background;
	ComponentContainer<Win> win;
	ComponentContainer<Lose> lose;
	// constructor that adds all containers for looping over them
	ECSRegistry()
	{
		// TODO: A1 add a LightUp component
		registry_list.push_back(&motions);
		registry_list.push_back(&collisions);
		registry_list.push_back(&players);
		registry_list.push_back(&meshPtrs);
		registry_list.push_back(&renderRequests);
		registry_list.push_back(&screenStates);
		registry_list.push_back(&debugComponents);
		registry_list.push_back(&colors);
		registry_list.push_back(&eatableComponents);
		registry_list.push_back(&deadlyComponents);
		registry_list.push_back(&playableComponents);
		registry_list.push_back(&enemies);
		registry_list.push_back(&items);
		registry_list.push_back(&projectiles);
		registry_list.push_back(&environments);
		registry_list.push_back(&goalDoors);
		registry_list.push_back(&animations);
		registry_list.push_back(&textBox);
		registry_list.push_back(&bosses);
		registry_list.push_back(&bubbles);
		registry_list.push_back(&background);
		registry_list.push_back(&win);
		registry_list.push_back(&lose);
	}

	void clear_all_components()
	{
		for (ContainerInterface* reg : registry_list)
			reg->clear();
	}

	void list_all_components()
	{
		printf("Debug info on all registry entries:\n");
		for (ContainerInterface* reg : registry_list)
			if (reg->size() > 0)
				printf("%4d components of type %s\n", (int)reg->size(), typeid(*reg).name());
	}

	void list_all_components_of(Entity e)
	{
		printf("Debug info on components of entity %u:\n", (unsigned int)e);
		for (ContainerInterface* reg : registry_list)
			if (reg->has(e))
				printf("type %s\n", typeid(*reg).name());
	}

	void remove_all_components_of(Entity e)
	{
		for (ContainerInterface* reg : registry_list)
			reg->remove(e);
	}
};

extern ECSRegistry registry;