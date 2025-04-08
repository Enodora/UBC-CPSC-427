// bubble_system.cpp
#include "bubble_system.hpp"
#include "common.hpp"
#include "tinyECS/registry.hpp"
#include "world_init.hpp"
#include <algorithm>

// Constants for bubble physics
// acceleration
const float BASE_BUOYANCY = 50.f;
const float GROWTH_RATE = 0.01f;
const float EXPLOSION_FRAME_DURATION = 150.0f;

void BubbleSystem::step(float elapsed_ms)
{
	for (Entity bubble : registry.bubbles.entities) {
		Bubble& bubbleComp = registry.bubbles.get(bubble);
		if (!registry.motions.has(bubble)) {
			continue;
		}
		Motion& motion = registry.motions.get(bubble);

		if (bubbleComp.exploded) {
			bubbleComp.animTimer += elapsed_ms;
			motion.velocity = vec2(0, 0);
			if (bubbleComp.animTimer >= EXPLOSION_FRAME_DURATION) {
				bubbleComp.animTimer -= EXPLOSION_FRAME_DURATION;
				bubbleComp.animFrame++;

				RenderRequest& rr = registry.renderRequests.get(bubble);
				if (bubbleComp.animFrame == 1) {
					rr.used_texture = TEXTURE_ASSET_ID::BUBBLE_ANIM2;
				} else if (bubbleComp.animFrame == 2) {
					rr.used_texture = TEXTURE_ASSET_ID::BUBBLE_ANIM3;
				} else {
					registry.remove_all_components_of(bubble);
					continue;
				}
			}
			continue;
		}

		bubbleComp.lifetime += elapsed_ms;

		// add drag based on the initial depth of the bubble
		float dragFactor = std::min(bubbleComp.waterDepth / 1000.f, 1.f);
		float netAcceleration = BASE_BUOYANCY * (1.f - dragFactor);
		motion.velocity.y -= netAcceleration * (elapsed_ms / 1000.f);

		// Update position based on velocity
		motion.position += motion.velocity * (elapsed_ms / 1000.f);

		// Increase bubble size for expansion animation
		if (motion.scale.x < 25.f) {
			motion.scale += vec2(GROWTH_RATE * elapsed_ms, GROWTH_RATE * elapsed_ms);
		}

		// Remove the bubble if it goes above the screen
		if ((motion.position.y + motion.scale.y) < 0) {
			registry.remove_all_components_of(bubble);
			continue;
		}

		// If the bubble exists for too long then remove it
		// helps optimize the game lol
		// max life time is random between 8000 and 10000
		int maxLifeTime = 8000 + rand() % 2000;
		if (bubbleComp.lifetime > maxLifeTime) {
			registry.remove_all_components_of(bubble);
			continue;
		}
	}
}
