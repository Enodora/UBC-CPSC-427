#include "animation_system.hpp"
#include "ai_system.hpp"
#include "world_init.hpp"
#include <iostream>

float ANIMATION_FRAME_TIME = 200.0f; // ms per frame

void AnimationSystem::step(float elapsed_ms) {

    Entity playerEntity = registry.players.entities[0];

    Motion &playerMotion = registry.motions.get(playerEntity);

    // if invader has animation
    if (registry.animations.has(playerEntity)) {
      Animation &anim = registry.animations.get(playerEntity);
      Motion &motion = registry.motions.get(playerEntity);
      //std::cout << motion.velocity[0] << " "<< motion.velocity[1]<< std::endl;

      anim.acc += elapsed_ms;
      // if time to change frame
      if (anim.acc >= ANIMATION_FRAME_TIME) {
        anim.acc -= ANIMATION_FRAME_TIME;
        anim.frame = (anim.frame + 1) % 3; // Cycle: 0, 1, 2

        RenderRequest &rr = registry.renderRequests.get(playerEntity);

        // Shoot animation
        if (anim.type == TEXTURE_ASSET_ID::PLAYER_SHOOT) {
          rr.used_texture = TEXTURE_ASSET_ID::PLAYER_SHOOT;
          if (anim.frame == 2) {
            anim.type = TEXTURE_ASSET_ID::PLAYER_RUN_1;
            anim.acc = 0.0f;
          }
        } 


        // Idle animation
        if (motion.velocity[0] < 20 && motion.velocity[0] > -20) {
          if (anim.type == TEXTURE_ASSET_ID::PLAYER_RUN_1) {
            if (anim.frame == 0)
              rr.used_texture = TEXTURE_ASSET_ID::PLAYER_IDLE_1;
            else if (anim.frame == 1)
              rr.used_texture = TEXTURE_ASSET_ID::PLAYER_IDLE_2;
            else if (anim.frame == 2)
              rr.used_texture = TEXTURE_ASSET_ID::PLAYER_IDLE_3;
          } 
        }

        // Run animation 
        if (motion.velocity[0] > 20 || motion.velocity[0] < -20) {
          // change texture based on invader type
          if (anim.type == TEXTURE_ASSET_ID::PLAYER_RUN_1) {
            if (anim.frame == 0)
              rr.used_texture = TEXTURE_ASSET_ID::PLAYER_RUN_1;
            else if (anim.frame == 1)
              rr.used_texture = TEXTURE_ASSET_ID::PLAYER_RUN_2;
            else if (anim.frame == 2)
              rr.used_texture = TEXTURE_ASSET_ID::PLAYER_RUN_3;
          } 
        }

        // Jump animation
        if (motion.velocity[1] > 20) {
            if (anim.frame == 0)
              rr.used_texture = TEXTURE_ASSET_ID::PLAYER_JUMP_1;
            else if (anim.frame == 1)
              rr.used_texture = TEXTURE_ASSET_ID::PLAYER_JUMP_2;
            else if (anim.frame == 2)
              rr.used_texture = TEXTURE_ASSET_ID::PLAYER_JUMP_3;
              anim.type = TEXTURE_ASSET_ID::PLAYER_RUN_1;
          } 
        
    }
    
  }
}
