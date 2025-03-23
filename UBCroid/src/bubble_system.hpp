// bubble_system.hpp
#pragma once
#include "tinyECS/tiny_ecs.hpp"
#include "common.hpp"

class BubbleSystem {
public:
    // Call this every frame with the elapsed time in milliseconds.
    void step(float elapsed_ms);
};
