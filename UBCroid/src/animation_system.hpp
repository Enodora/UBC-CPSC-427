#pragma once

#include "common.hpp"
#include "render_system.hpp"
#include "tinyECS/registry.hpp"

class AnimationSystem {
public:
  void step(float elapsed_ms);
};