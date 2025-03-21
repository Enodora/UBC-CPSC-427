// bubble_system.cpp
#include "bubble_system.hpp"
#include "world_init.hpp"
#include "tinyECS/registry.hpp"
#include "common.hpp"
#include <algorithm>

// Constants for bubble physics
// acceleration
const float BASE_BUOYANCY = 50.f;
 // Growth rate per ms
const float GROWTH_RATE   = 0.01f;

void BubbleSystem::step(float elapsed_ms) {
    for (Entity bubble : registry.bubbles.entities) {
        Bubble& bubbleComp = registry.bubbles.get(bubble);
        Motion& motion = registry.motions.get(bubble);
    
        // Update lifetime
        bubbleComp.lifetime += elapsed_ms;
    
        // add drag based on the initial depth of the bubble
        float dragFactor = std::min(bubbleComp.waterDepth / 1000, 1.f);
        // upward acceleration is reduced by dragFactor.
        float netAcceleration = BASE_BUOYANCY * (1.f - dragFactor);
    
        // Update upward velocity
        motion.velocity.y -= netAcceleration * (elapsed_ms / 1000.f);
    
        // Update position
        motion.position += motion.velocity * (elapsed_ms / 1000.f);
    
        // Increase bubble size for expansion animation
        // max 25
        if (motion.scale.x < 25.f) {
            motion.scale += vec2(GROWTH_RATE * elapsed_ms, GROWTH_RATE * elapsed_ms);
        }
    
        // Remove the bubble if it goes above the screen.
        if ((motion.position.y + motion.scale.y) < 0) {
            registry.remove_all_components_of(bubble);
        }

        // If the bubble exists for too long then remove it
        // helps optimize the game lol
        // max life time is random between 8000 and 10000
        int maxLifeTime =  8000 + rand() % 2000;
        if (bubbleComp.lifetime > maxLifeTime) {
            registry.remove_all_components_of(bubble);
        }
    }
}
