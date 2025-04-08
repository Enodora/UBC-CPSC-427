
#include "world_system.hpp"
#include <SDL.h>
#include <glm/trigonometric.hpp>
#include <iostream>
// internal
#include "render_system.hpp"
#include "tinyECS/registry.hpp"
#include "world_init.hpp"
#include "world_system.hpp"

void RenderSystem::drawGridLine(Entity entity, const mat3& projection)
{
	// Transformation code, see Rendering and Transformation in the template
	// specification for more info Incrementally updates transformation matrix,
	// thus ORDER IS IMPORTANT
	Transform transform;

	assert(registry.renderRequests.has(entity));
	const RenderRequest& render_request = registry.renderRequests.get(entity);

	const GLuint used_effect_enum = (GLuint)render_request.used_effect;
	assert(used_effect_enum != (GLuint)EFFECT_ASSET_ID::EFFECT_COUNT);
	const GLuint program = (GLuint)effects[used_effect_enum];

	// setting shaders
	glUseProgram(program);
	gl_has_errors();

	assert(render_request.used_geometry != GEOMETRY_BUFFER_ID::GEOMETRY_COUNT);
	const GLuint vbo = vertex_buffers[(GLuint)render_request.used_geometry];
	const GLuint ibo = index_buffers[(GLuint)render_request.used_geometry];

	// Setting vertex and index buffers
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	gl_has_errors();

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	gl_has_errors();

	if (render_request.used_effect == EFFECT_ASSET_ID::EGG) {
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		gl_has_errors();

		GLint in_color_loc = glGetAttribLocation(program, "in_color");
		gl_has_errors();

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(
			in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(ColoredVertex), (void*)0);
		gl_has_errors();

		glEnableVertexAttribArray(in_color_loc);
		glVertexAttribPointer(
			in_color_loc, 3, GL_FLOAT, GL_FALSE, sizeof(ColoredVertex), (void*)sizeof(vec3));
		gl_has_errors();
	} else {
		assert(false && "Type of render request not supported");
	}

	// Getting uniform locations for glUniform* calls
	GLint color_uloc = glGetUniformLocation(program, "fcolor");
	const vec3 color = registry.colors.has(entity) ? registry.colors.get(entity) : vec3(1);
	// CK: std::cout << "line color: " << color.r << ", " << color.g << ", " << color.b <<
	// std::endl;
	glUniform3fv(color_uloc, 1, (float*)&color);
	gl_has_errors();

	// Get number of indices from index buffer, which has elements uint16_t
	GLint size = 0;
	glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
	gl_has_errors();

	GLsizei num_indices = size / sizeof(uint16_t);

	GLint currProgram;
	glGetIntegerv(GL_CURRENT_PROGRAM, &currProgram);
	// Setting uniform values to the currently bound program
	GLuint transform_loc = glGetUniformLocation(currProgram, "transform");
	glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&transform.mat);
	gl_has_errors();

	GLuint projection_loc = glGetUniformLocation(currProgram, "projection");
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
	gl_has_errors();

	// Drawing of num_indices/3 triangles specified in the index buffer
	glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr);
	gl_has_errors();
}

void RenderSystem::drawEnvBlocks(
	const std::vector<vec2>& positions, const std::vector<vec2>& sizes, const mat3& projection)
{
	const GLuint used_effect_enum = (GLuint)EFFECT_ASSET_ID::ENV;
	const GLuint program = (GLuint)effects[used_effect_enum];
	glUseProgram(program);
	gl_has_errors();
	GLuint texture_id;
	if (WorldSystem::biome == "cyberpunk") {
		texture_id = texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::Wall];
	} else if (WorldSystem::biome == "ocean") {
		texture_id = texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::WATER_WALL];
	} else {
		texture_id = texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::DESERT_WALL];
	}
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture_id);
	glUniform1i(glGetUniformLocation(program, "envTexture"), 0);
	gl_has_errors();
	GLuint vbo = vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::SPRITE];
	GLuint ibo = index_buffers[(GLuint)GEOMETRY_BUFFER_ID::SPRITE];
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	gl_has_errors();
	GLint in_position_loc = glGetAttribLocation(program, "in_position");
	GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
	glEnableVertexAttribArray(in_position_loc);
	glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)0);
	gl_has_errors();
	glEnableVertexAttribArray(in_texcoord_loc);
	glVertexAttribPointer(
		in_texcoord_loc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)sizeof(vec3));
	gl_has_errors();
	for (size_t i = 0; i < positions.size(); ++i) {
		Transform transform;
		transform.translate(positions[i]);
		transform.scale(sizes[i]);
		GLuint transform_loc = glGetUniformLocation(program, "transform");
		glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&transform.mat);
		gl_has_errors();

		GLuint projection_loc = glGetUniformLocation(program, "projection");
		glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
		gl_has_errors();
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
		gl_has_errors();
	}
}

void RenderSystem::drawTexturedMesh(Entity entity, const mat3& projection)
{
	Motion& motion = registry.motions.get(entity);
	// Transformation code, see Rendering and Transformation in the template
	// specification for more info Incrementally updates transformation matrix,
	// thus ORDER IS IMPORTANT
	Transform transform;
	transform.translate(motion.position);
	transform.scale(motion.scale);
	transform.rotate(radians(motion.angle));

	assert(registry.renderRequests.has(entity));
	const RenderRequest& render_request = registry.renderRequests.get(entity);

	const GLuint used_effect_enum = (GLuint)render_request.used_effect;
	assert(used_effect_enum != (GLuint)EFFECT_ASSET_ID::EFFECT_COUNT);
	const GLuint program = (GLuint)effects[used_effect_enum];

	// Setting shaders
	glUseProgram(program);
	gl_has_errors();

	assert(render_request.used_geometry != GEOMETRY_BUFFER_ID::GEOMETRY_COUNT);
	const GLuint vbo = vertex_buffers[(GLuint)render_request.used_geometry];
	const GLuint ibo = index_buffers[(GLuint)render_request.used_geometry];

	// Setting vertex and index buffers
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	gl_has_errors();

	// texture-mapped entities - use data location as in the vertex buffer
	if (render_request.used_effect == EFFECT_ASSET_ID::TEXTURED) {
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		GLint in_texcoord_loc = glGetAttribLocation(program, "in_texcoord");
		gl_has_errors();
		assert(in_texcoord_loc >= 0);

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(
			in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)0);
		gl_has_errors();

		glEnableVertexAttribArray(in_texcoord_loc);
		glVertexAttribPointer(in_texcoord_loc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex),
			(void*)sizeof(vec3)); // note the stride to skip the preceeding vertex position

		// Enabling and binding texture to slot 0
		glActiveTexture(GL_TEXTURE0);
		gl_has_errors();

		assert(registry.renderRequests.has(entity));
		GLuint texture_id
			= texture_gl_handles[(GLuint)registry.renderRequests.get(entity).used_texture];

		glBindTexture(GL_TEXTURE_2D, texture_id);
		gl_has_errors();
	}
	// .obj entities
	else if (render_request.used_effect == EFFECT_ASSET_ID::CHICKEN
		|| render_request.used_effect == EFFECT_ASSET_ID::EGG) {
		GLint in_position_loc = glGetAttribLocation(program, "in_position");
		GLint in_color_loc = glGetAttribLocation(program, "in_color");
		gl_has_errors();

		glEnableVertexAttribArray(in_position_loc);
		glVertexAttribPointer(
			in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(ColoredVertex), (void*)0);
		gl_has_errors();

		glEnableVertexAttribArray(in_color_loc);
		glVertexAttribPointer(
			in_color_loc, 3, GL_FLOAT, GL_FALSE, sizeof(ColoredVertex), (void*)sizeof(vec3));
		gl_has_errors();
	} else {
		assert(false && "Type of render request not supported");
	}

	// Getting uniform locations for glUniform* calls
	GLint color_uloc = glGetUniformLocation(program, "fcolor");
	const vec3 color = registry.colors.has(entity) ? registry.colors.get(entity) : vec3(1);
	glUniform3fv(color_uloc, 1, (float*)&color);
	gl_has_errors();

	// Get number of indices from index buffer, which has elements uint16_t
	GLint size = 0;
	glGetBufferParameteriv(GL_ELEMENT_ARRAY_BUFFER, GL_BUFFER_SIZE, &size);
	gl_has_errors();

	GLsizei num_indices = size / sizeof(uint16_t);
	// GLsizei num_triangles = num_indices / 3;

	GLint currProgram;
	glGetIntegerv(GL_CURRENT_PROGRAM, &currProgram);
	// Setting uniform values to the currently bound program
	GLuint transform_loc = glGetUniformLocation(currProgram, "transform");
	glUniformMatrix3fv(transform_loc, 1, GL_FALSE, (float*)&transform.mat);
	gl_has_errors();

	GLuint projection_loc = glGetUniformLocation(currProgram, "projection");
	glUniformMatrix3fv(projection_loc, 1, GL_FALSE, (float*)&projection);
	gl_has_errors();

	// Drawing of num_indices/3 triangles specified in the index buffer
	glDrawElements(GL_TRIANGLES, num_indices, GL_UNSIGNED_SHORT, nullptr);
	gl_has_errors();
}

// first draw to an intermediate texture,
// apply the "vignette" texture, when requested
// then draw the intermediate texture
void RenderSystem::drawToScreen()
{
	// Setting shaders
	// get the vignette texture, sprite mesh, and program
	glUseProgram(effects[(GLuint)EFFECT_ASSET_ID::VIGNETTE]);
	gl_has_errors();

	// Clearing backbuffer
	int w, h;
	glfwGetFramebufferSize(window, &w,
		&h); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, w, h);
	glDepthRange(0, 10);
	glClearColor(1.f, 0, 0, 1.0);
	glClearDepth(1.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	gl_has_errors();
	// Enabling alpha channel for textures
	glDisable(GL_BLEND);
	// glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_DEPTH_TEST);

	// Draw the screen texture on the quad geometry
	glBindBuffer(GL_ARRAY_BUFFER, vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,
		index_buffers[(GLuint)
				GEOMETRY_BUFFER_ID::SCREEN_TRIANGLE]); // Note, GL_ELEMENT_ARRAY_BUFFER associates
													   // indices to the bound GL_ARRAY_BUFFER
	gl_has_errors();

	// add the "vignette" effect
	const GLuint vignette_program = effects[(GLuint)EFFECT_ASSET_ID::VIGNETTE];

	// set clock
	GLuint time_uloc = glGetUniformLocation(vignette_program, "time");
	GLuint dead_timer_uloc = glGetUniformLocation(vignette_program, "darken_screen_factor");

	glUniform1f(time_uloc, (float)(glfwGetTime() * 10.0f));

	ScreenState& screen = registry.screenStates.get(screen_state_entity);
	// std::cout << "screen.darken_screen_factor: " << screen.darken_screen_factor << " entity id: "
	// << screen_state_entity << std::endl;
	glUniform1f(dead_timer_uloc, screen.darken_screen_factor);
	gl_has_errors();

	// Set the vertex position and vertex texture coordinates (both stored in the
	// same VBO)
	GLint in_position_loc = glGetAttribLocation(vignette_program, "in_position");
	glEnableVertexAttribArray(in_position_loc);
	glVertexAttribPointer(in_position_loc, 3, GL_FLOAT, GL_FALSE, sizeof(vec3), (void*)0);
	gl_has_errors();

	// Bind our texture in Texture Unit 0
	glActiveTexture(GL_TEXTURE0);

	glBindTexture(GL_TEXTURE_2D, off_screen_render_buffer_color);
	gl_has_errors();

	// Draw
	glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT,
		nullptr); // one triangle = 3 vertices; nullptr indicates that there is
				  // no offset from the bound index buffer
	gl_has_errors();

	// game clear message drawing process
	// if (screen.showGameClear) {

	// }
	// then swap buffer to show the message
	// glfwSwapBuffers(window);
}

// Render our game world
// http://www.opengl-tutorial.org/intermediate-tutorials/tutorial-14-render-to-texture/
void RenderSystem::draw(std::vector<vec2> env_positions, std::vector<vec2> env_sizes,
	int levelIndex, std::string biomeType, int elapsed_ms)
{
	if (WorldSystem::showIntroScreen) {
		drawIntroScreen();
		return;
	}

	if (WorldSystem::showCharacterSelectScreen) {
        drawCharacterSelectScreen();
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
    gl_has_errors();
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


    if (WorldSystem::lose) {
        mat3 projection_2D = createProjectionMatrix();
        Entity lose = registry.lose.entities[0];
        drawTexturedMesh(lose, projection_2D);
        
        drawToScreen();
        glfwSwapBuffers(window);
        gl_has_errors();
        return;
    }

    if (WorldSystem::win && !registry.win.entities.empty()) {

        mat3 projection_2D = createProjectionMatrix();
        Entity win = registry.win.entities[0];
        drawTexturedMesh(win, projection_2D);
        
        drawToScreen();
        glfwSwapBuffers(window);
        gl_has_errors();
        return;
    }
    
	// Getting size of window
	int w, h;
	glfwGetFramebufferSize(window, &w,
		&h); // Note, this will be 2x the resolution given to glfwCreateWindow on retina displays

	// First render to the custom framebuffer
	glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
	gl_has_errors();

	// clear backbuffer
	glViewport(0, 0, w, h);
	glDepthRange(0.00001, 10);

	// white background
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f);

	glClearDepth(10.f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDisable(GL_DEPTH_TEST); // native OpenGL does not work with a depth buffer
							  // and alpha blending, one would have to sort
							  // sprites back to front
	gl_has_errors();

	mat3 projection_2D = createProjectionMatrix();

	// draw all entities with a render request to the frame buffer
	// std::cout << "biome: " << WorldSystem::biome << std::endl;
	// std::cout << "background size: " << registry.background.entities.size() << std::endl;
	if (!registry.background.entities.empty()) {
		Entity backgroundEntity;
		if (WorldSystem::biome == "cyberpunk") {
			backgroundEntity = registry.background.entities[0];
		} else if (WorldSystem::biome == "ocean") {
			backgroundEntity = registry.background.entities[1];
		} else {
			backgroundEntity = registry.background.entities[2];
		}
		if (registry.motions.has(backgroundEntity)) {
			drawTexturedMesh(backgroundEntity, projection_2D);
		}
	}
	for (Entity entity : registry.renderRequests.entities) {
		if (registry.motions.has(entity) && !registry.background.has(entity) && !registry.win.has(entity) && !registry.lose.has(entity)) {
			if (registry.enemies.has(entity)) {
				Enemy& enemy = registry.enemies.get(entity);
				if (enemy.biome == WorldSystem::biome) {
					drawTexturedMesh(entity, projection_2D);
				}
			} else {

				drawTexturedMesh(entity, projection_2D);
			}
		}
	}

	drawEnvBlocks(env_positions, env_sizes, projection_2D);
	glBindVertexArray(m_font_VAO);
	glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glm::mat4 trans = glm::mat4(1.0f);
	renderText("MiniMap", 75.0f, 600.0f, 0.5f, glm::vec3(1.0f, 1.0f, 1.0f), trans);
	renderText("Health Bar", 75.0f, 830.0f, 0.5f, glm::vec3(1.0f, 1.0f, 1.0f), trans);
	// draw framebuffer to screen
	// adding "vignette" effect when applied
	drawToScreen();

	glClear(GL_DEPTH_BUFFER_BIT);

	float healthFraction = 1.0f;
	if (!registry.players.entities.empty()) {
		int health = registry.players.get(registry.players.entities[0]).health;
		healthFraction = health / PLAYER_HEALTH; // assuming full health is 100
	}

	// Assume player always on screen
	// Draw UI healthbar in screen space
	// it is fixed to the top left of the screen
	drawUIPlayerHealthBar(healthFraction);

	drawUIAmmoCount();
	if (WorldSystem::biome == "desert") {
		drawFireCount();
	}
	// kinda inefficient to loop through all enemies just to find the boss
	bool is_boss_on_screen = false;
	float boss_health_fraction = 1.0f;
	if (!registry.bosses.entities.empty()) {
		is_boss_on_screen = true;
		// ASSUME ONLY ONE BOSS ON SCREEN
		int health = registry.enemies.get(registry.bosses.entities[0]).health;
		boss_health_fraction = health / BOSS_HEALTH; // assuming full health is 100
	}

	// Draw UI healthbar in screen space
	// it is fixed to the top right of the screen
	// but only if a boss exists
	if (is_boss_on_screen) {
		drawUIBossHealthBar(boss_health_fraction);
	}

	// Draw buff icon beside health bar
	Player& player = registry.players.get(registry.players.entities[0]);
	if (player.curr_effect != ITEM_EFFECT::NONE) {
		drawUIPlayerBuffSprite(player.curr_effect);
	}

	drawMiniMap(levelIndex, biomeType, elapsed_ms);

	// flicker-free display with a double buffer
	glfwSwapBuffers(window);
	gl_has_errors();
}

mat3 RenderSystem::createProjectionMatrix()
{
	// fake projection matrix, scaled to window coordinates
	// float left = 0.f;
	// float top = 0.f;
	// float right = (float)WINDOW_WIDTH_PX;
	// float bottom = (float)WINDOW_HEIGHT_PX;

	// float sx = 2.f / (right - left);
	// float sy = 2.f / (top - bottom);
	// float tx = -(right + left) / (right - left);
	// float ty = -(top + bottom) / (top - bottom);

	// return { { sx, 0.f, 0.f }, { 0.f, sy, 0.f }, { tx, ty, 1.f } };

	// Camera code. Uncomment when healthbar is updated
	float halfWidth = WINDOW_WIDTH_PX / 2.0f;
	float halfHeight = WINDOW_HEIGHT_PX / 2.0f;
	float left = -halfWidth;
	float right = halfWidth;
	float bottom = halfHeight;
	float top = -halfHeight;

	// Calculate scale factors.
	float sx = 2.f / (right - left); // 2 / WINDOW_WIDTH_PX
	float sy = 2.f / (top - bottom); // 2 / WINDOW_HEIGHT_PX

	float tx = 0;
	float ty = 0;

	mat3 proj = { { sx, 0.f, 0.f }, { 0.f, sy, 0.f }, { tx, ty, 1.f } };

	// view
	mat3 view
		= { { zoom, 0, 0 }, { 0, zoom, 0 }, { -cameraPos.x * zoom, -cameraPos.y * zoom, 1.f } };

	return proj * view;
}

void RenderSystem::drawUIPlayerBuffSprite(ITEM_EFFECT effect)
{
	// 0,0 at bottom left
	mat3 uiProjection
		= { { 2.0f / WINDOW_WIDTH_PX, 0, 0 }, { 0, 2.0f / WINDOW_HEIGHT_PX, 0 }, { -1, -1, 1 } };

	float buffSize = 30.0f;

	float posX = 540;
	float posY = WINDOW_HEIGHT_PX - 5;

	GLuint shader = effects[(int)EFFECT_ASSET_ID::TEXTURED];
	glUseProgram(shader);

	glUniformMatrix3fv(
		glGetUniformLocation(shader, "projection"), 1, GL_FALSE, (float*)&uiProjection);

	Transform transform;
	transform.translate(vec2(posX, posY - buffSize));
	transform.scale(vec2(buffSize, buffSize * -1.0f));
	glUniformMatrix3fv(
		glGetUniformLocation(shader, "transform"), 1, GL_FALSE, (float*)&transform.mat);
	GLuint buffTexture;
	if (effect == ITEM_EFFECT::STRENGTH) {
		buffTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::BUFF_STRENGTH];
	} else if (effect == ITEM_EFFECT::AGILITY) {
		buffTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::BUFF_AGILITY];
	} else if (effect == ITEM_EFFECT::INVISIBILITY) {
		buffTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::BUFF_INVISIBILITY];
	}
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, buffTexture);
	glUniform1i(glGetUniformLocation(shader, "texture0"), 0);

	GLuint vbo = vertex_buffers[(int)GEOMETRY_BUFFER_ID::SPRITE];
	GLuint ibo = index_buffers[(int)GEOMETRY_BUFFER_ID::SPRITE];
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

	GLint posLoc = glGetAttribLocation(shader, "in_position");
	GLint texLoc = glGetAttribLocation(shader, "in_texcoord");
	glEnableVertexAttribArray(posLoc);
	glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)0);
	glEnableVertexAttribArray(texLoc);
	glVertexAttribPointer(
		texLoc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)sizeof(vec3));

	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

void RenderSystem::drawUIPlayerHealthBar(float healthFraction)
{
	// screen space proj matrix
	mat3 uiProjection
		= { { 2.0f / WINDOW_WIDTH_PX, 0, 0 }, { 0, 2.0f / WINDOW_HEIGHT_PX, 0 }, { -1, -1, 1 } };

	float fullBarWidth = 500.0f;
	float barHeight = 30.0f;

	float left = 20.0f;
	float bottom = WINDOW_HEIGHT_PX - left - barHeight;
	float currentBarWidth = fullBarWidth * healthFraction;

	// Background quad (gray) - to show total health even when damage is taken
	std::vector<UIVertex> grayVert = { { vec3(left, bottom, 0), vec3(0.3f, 0.3f, 0.3f) },
		{ vec3(left + fullBarWidth, bottom, 0), vec3(0.3f, 0.3f, 0.3f) },
		{ vec3(left + fullBarWidth, bottom + barHeight, 0), vec3(0.3f, 0.3f, 0.3f) },
		{ vec3(left, bottom + barHeight, 0), vec3(0.3f, 0.3f, 0.3f) } };
	std::vector<uint16_t> grayIndicies = { 0, 1, 2, 2, 3, 0 };

	// The actual health of the player (green)
	std::vector<UIVertex> greenVert = { { vec3(left, bottom, 0), vec3(0.0f, 1.0f, 0.0f) },
		{ vec3(left + currentBarWidth, bottom, 0), vec3(0.0f, 1.0f, 0.0f) },
		{ vec3(left + currentBarWidth, bottom + barHeight, 0), vec3(0.0f, 1.0f, 0.0f) },
		{ vec3(left, bottom + barHeight, 0), vec3(0.0f, 1.0f, 0.0f) } };
	std::vector<uint16_t> greenIndicies = { 0, 1, 2, 2, 3, 0 };

	// add shaders
	GLuint uiProgram = effects[(GLuint)EFFECT_ASSET_ID::EGG];
	glUseProgram(uiProgram);

	GLint projLoc = glGetUniformLocation(uiProgram, "projection");
	glUniformMatrix3fv(projLoc, 1, GL_FALSE, (float*)&uiProjection);

	mat3 identity = { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, { 0.f, 0.f, 1.f } };

	GLint transformLoc = glGetUniformLocation(uiProgram, "transform");
	glUniformMatrix3fv(transformLoc, 1, GL_FALSE, (float*)&identity);

	GLint fcolorLoc = glGetUniformLocation(uiProgram, "fcolor");
	glUniform3f(fcolorLoc, 1.0f, 1.0f, 1.0f);

	// Get attribute locations
	GLint posLoc = glGetAttribLocation(uiProgram, "in_position");
	GLint colLoc = glGetAttribLocation(uiProgram, "in_color");

	GLuint vbo, ibo;

	// draw the gray bg
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(
		GL_ARRAY_BUFFER, grayVert.size() * sizeof(UIVertex), grayVert.data(), GL_STATIC_DRAW);

	glGenBuffers(1, &ibo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, grayIndicies.size() * sizeof(uint16_t),
		grayIndicies.data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(posLoc);
	glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)0);
	glEnableVertexAttribArray(colLoc);
	glVertexAttribPointer(colLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)sizeof(vec3));

	glDrawElements(GL_TRIANGLES, grayIndicies.size(), GL_UNSIGNED_SHORT, 0);

	glDeleteBuffers(1, &vbo);
	glDeleteBuffers(1, &ibo);

	// draw the green health bar
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(
		GL_ARRAY_BUFFER, greenVert.size() * sizeof(UIVertex), greenVert.data(), GL_STATIC_DRAW);

	glGenBuffers(1, &ibo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, greenIndicies.size() * sizeof(uint16_t),
		greenIndicies.data(), GL_STATIC_DRAW);

	glEnableVertexAttribArray(posLoc);
	glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)0);
	glEnableVertexAttribArray(colLoc);
	glVertexAttribPointer(colLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)sizeof(vec3));

	glDrawElements(GL_TRIANGLES, greenIndicies.size(), GL_UNSIGNED_SHORT, 0);

	glDeleteBuffers(1, &vbo);
	glDeleteBuffers(1, &ibo);
}

void RenderSystem::drawUIBossHealthBar(float healthFraction)
{
	// screen space proj matrix
	mat3 uiProjection
		= { { 2.0f / WINDOW_WIDTH_PX, 0, 0 }, { 0, 2.0f / WINDOW_HEIGHT_PX, 0 }, { -1, -1, 1 } };

	float fullBarWidth = 500.0f;
	float barHeight = 30.0f;
	float margin = 20.0f;

	// health bar is on top right
	float left = WINDOW_WIDTH_PX - margin - fullBarWidth;
	float bottom = WINDOW_HEIGHT_PX - margin - barHeight;
	float currentBarWidth = fullBarWidth * healthFraction;

	// Background quad (gray) - to show total health even when damage is taken
	std::vector<UIVertex> grayVert = { { vec3(left, bottom, 0), vec3(0.3f, 0.3f, 0.3f) },
		{ vec3(left + fullBarWidth, bottom, 0), vec3(0.3f, 0.3f, 0.3f) },
		{ vec3(left + fullBarWidth, bottom + barHeight, 0), vec3(0.3f, 0.3f, 0.3f) },
		{ vec3(left, bottom + barHeight, 0), vec3(0.3f, 0.3f, 0.3f) } };
	std::vector<uint16_t> grayIndices = { 0, 1, 2, 2, 3, 0 };

	// actual healthbar (red)
	std::vector<UIVertex> redVert = { { vec3(left, bottom, 0), vec3(1.0f, 0.0f, 0.0f) },
		{ vec3(left + currentBarWidth, bottom, 0), vec3(1.0f, 0.0f, 0.0f) },
		{ vec3(left + currentBarWidth, bottom + barHeight, 0), vec3(1.0f, 0.0f, 0.0f) },
		{ vec3(left, bottom + barHeight, 0), vec3(1.0f, 0.0f, 0.0f) } };
	std::vector<uint16_t> redIndices = { 0, 1, 2, 2, 3, 0 };

	// use shader
	GLuint uiProgram = effects[(GLuint)EFFECT_ASSET_ID::EGG];
	glUseProgram(uiProgram);

	// Set the projection matrix uniform
	GLint projLoc = glGetUniformLocation(uiProgram, "projection");
	glUniformMatrix3fv(projLoc, 1, GL_FALSE, (float*)&uiProjection);

	mat3 ident = { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, { 0.f, 0.f, 1.f } };

	GLint transformLoc = glGetUniformLocation(uiProgram, "transform");
	glUniformMatrix3fv(transformLoc, 1, GL_FALSE, (float*)&ident);

	// Ensure that the shader uses the vertex colors (set fcolor to white)
	GLint fcolorLoc = glGetUniformLocation(uiProgram, "fcolor");
	glUniform3f(fcolorLoc, 1.0f, 1.0f, 1.0f);

	// Get attribute locations for position and color.
	GLint posLoc = glGetAttribLocation(uiProgram, "in_position");
	GLint colLoc = glGetAttribLocation(uiProgram, "in_color");

	GLuint vbo, ibo;

	// Draw gray background
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(
		GL_ARRAY_BUFFER, grayVert.size() * sizeof(UIVertex), grayVert.data(), GL_STATIC_DRAW);

	glGenBuffers(1, &ibo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, grayIndices.size() * sizeof(uint16_t), grayIndices.data(),
		GL_STATIC_DRAW);

	glEnableVertexAttribArray(posLoc);
	glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)0);
	glEnableVertexAttribArray(colLoc);
	glVertexAttribPointer(colLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)sizeof(vec3));

	glDrawElements(GL_TRIANGLES, grayIndices.size(), GL_UNSIGNED_SHORT, 0);

	glDeleteBuffers(1, &vbo);
	glDeleteBuffers(1, &ibo);

	// Draw red foreground (boss health)
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(
		GL_ARRAY_BUFFER, redVert.size() * sizeof(UIVertex), redVert.data(), GL_STATIC_DRAW);

	glGenBuffers(1, &ibo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, redIndices.size() * sizeof(uint16_t), redIndices.data(),
		GL_STATIC_DRAW);

	glEnableVertexAttribArray(posLoc);
	glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)0);
	glEnableVertexAttribArray(colLoc);
	glVertexAttribPointer(colLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)sizeof(vec3));

	glDrawElements(GL_TRIANGLES, redIndices.size(), GL_UNSIGNED_SHORT, 0);

	glDeleteBuffers(1, &vbo);
	glDeleteBuffers(1, &ibo);
}

void RenderSystem::drawUIAmmoCount()
{
	mat3 uiProjection
		= { { 2.0f / WINDOW_WIDTH_PX, 0, 0 }, { 0, 2.0f / WINDOW_HEIGHT_PX, 0 }, { -1, -1, 1 } };

	float radius = 10.0f;
	float spacing = 5.0f;
	float marginRight = 40.0f;
	float marginBottom = 20.0f;

	float centerX = WINDOW_WIDTH_PX - marginRight - radius;

	float baseCenterY = marginBottom + radius;

	// player current ammo count
	int ammo = 0;
	if (!registry.players.entities.empty()) {
		Entity playerEntity = registry.players.entities[0];
		ammo = registry.players.get(playerEntity).ammo;
	}

	GLuint uiProgram = effects[(GLuint)EFFECT_ASSET_ID::EGG];
	glUseProgram(uiProgram);
	glUniformMatrix3fv(
		glGetUniformLocation(uiProgram, "projection"), 1, GL_FALSE, (float*)&uiProjection);
	// Use an identity transform for UI.
	mat3 identity = { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, { 0.f, 0.f, 1.f } };
	glUniformMatrix3fv(
		glGetUniformLocation(uiProgram, "transform"), 1, GL_FALSE, (float*)&identity);

	glUniform3f(glGetUniformLocation(uiProgram, "fcolor"), 1.0f, 1.0f, 1.0f);

	const int segments = 20;

	// 5 bullets
	for (int i = 0; i < 5; i++) {
		float circleCenterX = centerX;
		float circleCenterY = baseCenterY + i * (2 * radius + spacing);

		// yellow bullet
		vec3 bulletColor = (i < ammo) ? vec3(1.0f, 1.0f, 0.0f) : vec3(0.3f, 0.3f, 0.3f);

		std::vector<UIVertex> circleVertices;
		circleVertices.reserve(segments + 2);
		circleVertices.push_back({ vec3(circleCenterX, circleCenterY, 0), bulletColor });

		for (int j = 0; j <= segments; j++) {
			float theta = 2.0f * M_PI * j / segments;
			float x = circleCenterX + radius * cos(theta);
			float y = circleCenterY + radius * sin(theta);
			circleVertices.push_back({ vec3(x, y, 0), bulletColor });
		}

		// Create a temporary VBO
		GLuint vbo;
		glGenBuffers(1, &vbo);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, circleVertices.size() * sizeof(UIVertex),
			circleVertices.data(), GL_STATIC_DRAW);

		GLint posLoc = glGetAttribLocation(uiProgram, "in_position");
		GLint colLoc = glGetAttribLocation(uiProgram, "in_color");
		glEnableVertexAttribArray(posLoc);
		glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)0);
		glEnableVertexAttribArray(colLoc);
		glVertexAttribPointer(colLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)sizeof(vec3));

		glDrawArrays(GL_TRIANGLE_FAN, 0, circleVertices.size());
		glDeleteBuffers(1, &vbo);
	}

	// TODO - implement freetype text rendering
	// If no ammo remains
	// display a message to reload
	// if (ammo <= 0) {
	// 	float textPosX = WINDOW_WIDTH_PX - 250;
	// 	float textPosY = baseCenterY + 5 * (2 * radius + spacing) - 15;
	// 	drawText("Press E to reload", vec2(textPosX, textPosY), vec2(10, 10));
	// }
}

void RenderSystem::drawFireCount()
{
	mat3 uiProjection
		= { { 2.0f / WINDOW_WIDTH_PX, 0, 0 }, { 0, 2.0f / WINDOW_HEIGHT_PX, 0 }, { -1, -1, 1 } };

	float fireWidth = 100.0f;
	float fireHeight = 100.0f;

	float spacing = 5.0f;
	float marginRight = 40.0f;
	float marginBottom = 100.0f;

	float centerX = WINDOW_WIDTH_PX - fireWidth / 2;
	float baseCenterY = marginBottom + fireHeight;

	int fireCount = WorldSystem::fire_count;
	int nonFireCount = 5 - fireCount;

	GLuint shader = effects[(GLuint)EFFECT_ASSET_ID::TEXTURED];
	glUseProgram(shader);

	glUniformMatrix3fv(
		glGetUniformLocation(shader, "projection"), 1, GL_FALSE, (float*)&uiProjection);
	glUniform3f(glGetUniformLocation(shader, "fcolor"), 1.0f, 1.0f, 1.0f);
	glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	GLuint fireTextureIdRed = texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::FIRE_RED];
	GLuint fireTextureIdBlack = texture_gl_handles[(GLuint)TEXTURE_ASSET_ID::FIRE_BLACK];

	for (int i = 0; i < 5; i++) {
		float fireCenterX = centerX;
		float fireCenterY = baseCenterY + (4 - i) * (fireHeight + spacing);

		if (i < nonFireCount) {
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, fireTextureIdBlack);
			glUniform1i(glGetUniformLocation(shader, "texture0"), 0);
		} else {
			glActiveTexture(GL_TEXTURE0);
			glBindTexture(GL_TEXTURE_2D, fireTextureIdRed);
			glUniform1i(glGetUniformLocation(shader, "texture0"), 0);
		}

		GLuint vbo = vertex_buffers[(GLuint)GEOMETRY_BUFFER_ID::SPRITE];
		GLuint ibo = index_buffers[(GLuint)GEOMETRY_BUFFER_ID::SPRITE];
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

		GLint posLoc = glGetAttribLocation(shader, "in_position");
		GLint texLoc = glGetAttribLocation(shader, "in_texcoord");
		glEnableVertexAttribArray(posLoc);
		glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)0);
		glEnableVertexAttribArray(texLoc);
		glVertexAttribPointer(
			texLoc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)sizeof(vec3));

		Transform transform;
		transform.translate(vec2(fireCenterX, fireCenterY));
		transform.scale(vec2(fireWidth, -fireHeight));

		glUniformMatrix3fv(
			glGetUniformLocation(shader, "transform"), 1, GL_FALSE, (float*)&transform.mat);

		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);
	}

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
}

// TODO - implement freetype text rendering
void RenderSystem::drawText(const std::string& text, vec2 pos, vec2 charSize) { }

void RenderSystem::drawMiniMap(int levelIndex, std::string biome, int elapsed_ms)
{
	// 0,0 at bottom left
	mat3 uiProjection
		= { { 2.0f / WINDOW_WIDTH_PX, 0, 0 }, { 0, 2.0f / WINDOW_HEIGHT_PX, 0 }, { -1, -1, 1 } };

	float miniMapWidth = WINDOW_WIDTH_PX / 5;
	float miniMapHeight = WINDOW_HEIGHT_PX / 5;

	float posX = 0 + 150 + 20;
	float posY = WINDOW_HEIGHT_PX;

	GLuint shader = effects[(int)EFFECT_ASSET_ID::TEXTURED];
	glUseProgram(shader);

	glUniformMatrix3fv(
		glGetUniformLocation(shader, "projection"), 1, GL_FALSE, (float*)&uiProjection);

	Transform transform;
	transform.translate(vec2(posX, posY - miniMapHeight));
	transform.scale(vec2(miniMapWidth, miniMapHeight * -1.0f));
	glUniformMatrix3fv(
		glGetUniformLocation(shader, "transform"), 1, GL_FALSE, (float*)&transform.mat);
	GLuint minimapTexture;
	// std::cout << "biome: " << biome << std::endl;
	// std::cout << "levelIndex: " << levelIndex << std::endl;
	if (levelIndex == 1 && biome == "cyberpunk") {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_ONE_MAP];
	} else if (levelIndex == 1 && biome == "desert") {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_DESERT_MAP];
	} else if (levelIndex == 1 && biome == "ocean") {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_UNDERWATER_MAP];
	} else if (levelIndex == 2) {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_TWO_MAP];
	} else if (levelIndex == 3) {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_THREE_MAP];
	} else if (levelIndex == 4) {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_FOUR_MAP];
	} else if (levelIndex == 5) {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_SIX_MAP];
	} else if (levelIndex == 6) {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_SEVEN_MAP];
	} else if (levelIndex == 7) {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_EIGHT_MAP];
	} else if (levelIndex == 8) {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_NINE_MAP];
	} else if (levelIndex == 9) {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_TEN_MAP];
	} else if (levelIndex == 10) {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_ELEVEN_MAP];
	} else {
		minimapTexture = texture_gl_handles[(int)TEXTURE_ASSET_ID::LEVEL_ONE_MAP];
	}
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, minimapTexture);
	glUniform1i(glGetUniformLocation(shader, "texture0"), 0);

	GLuint vbo = vertex_buffers[(int)GEOMETRY_BUFFER_ID::SPRITE];
	GLuint ibo = index_buffers[(int)GEOMETRY_BUFFER_ID::SPRITE];
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);

	GLint posLoc = glGetAttribLocation(shader, "in_position");
	GLint texLoc = glGetAttribLocation(shader, "in_texcoord");
	glEnableVertexAttribArray(posLoc);
	glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)0);
	glEnableVertexAttribArray(texLoc);
	glVertexAttribPointer(
		texLoc, 2, GL_FLOAT, GL_FALSE, sizeof(TexturedVertex), (void*)sizeof(vec3));

	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);

	GLuint uiProgram = effects[(int)EFFECT_ASSET_ID::EGG];
	glUseProgram(uiProgram);
	glUniformMatrix3fv(
		glGetUniformLocation(uiProgram, "projection"), 1, GL_FALSE, (float*)&uiProjection);
	mat3 identity = { { 1.f, 0.f, 0.f }, { 0.f, 1.f, 0.f }, { 0.f, 0.f, 1.f } };
	glUniformMatrix3fv(
		glGetUniformLocation(uiProgram, "transform"), 1, GL_FALSE, (float*)&identity);
	glUniform3f(glGetUniformLocation(uiProgram, "fcolor"), 1.0f, 1.0f, 1.0f);

	float dotSize = 5.0f;
	std::vector<UIVertex> enemyDots;
	std::vector<uint16_t> enemyDotIndices;
	int dotIndex = 0;

	render_minimap_counter += elapsed_ms;
	// std::cout << "render_minimap_counter: " << render_minimap_counter << std::endl;
	// render enemies every 2.5 sec to save performance
	if (render_minimap_counter >= 2500) {
		render_minimap_counter = 0;
		return;
	}

	// Loop through all enemies
	for (Entity enemy : registry.enemies.entities) {
		if (!registry.motions.has(enemy)) {
			continue;
		}
		if (!registry.enemies.has(enemy)) {
			continue;
		}
		Motion& enemyMotion = registry.motions.get(enemy);
		vec2 enemyPos = enemyMotion.position;
		Enemy& enemyData = registry.enemies.get(enemy);
		if (enemyData.biome != biome) {
			continue;
		}

		float dotX = (posX - 150) + (enemyPos.x / (float)WINDOW_WIDTH_PX) * miniMapWidth;
		float dotY
			= (posY - miniMapHeight + 90) + (enemyPos.y / (float)WINDOW_HEIGHT_PX) * -miniMapHeight;

		enemyDots.push_back({ vec3(dotX - dotSize / 2, dotY - dotSize / 2, 0), vec3(1, 0, 0) });
		enemyDots.push_back({ vec3(dotX + dotSize / 2, dotY - dotSize / 2, 0), vec3(1, 0, 0) });
		enemyDots.push_back({ vec3(dotX + dotSize / 2, dotY + dotSize / 2, 0), vec3(1, 0, 0) });
		enemyDots.push_back({ vec3(dotX - dotSize / 2, dotY + dotSize / 2, 0), vec3(1, 0, 0) });

		enemyDotIndices.push_back(dotIndex + 0);
		enemyDotIndices.push_back(dotIndex + 1);
		enemyDotIndices.push_back(dotIndex + 2);
		enemyDotIndices.push_back(dotIndex + 2);
		enemyDotIndices.push_back(dotIndex + 3);
		enemyDotIndices.push_back(dotIndex + 0);
		dotIndex += 4;
	}

	if (!enemyDots.empty()) {
		GLuint dotVBO, dotIBO;
		glGenBuffers(1, &dotVBO);
		glBindBuffer(GL_ARRAY_BUFFER, dotVBO);
		glBufferData(
			GL_ARRAY_BUFFER, enemyDots.size() * sizeof(UIVertex), enemyDots.data(), GL_STATIC_DRAW);

		glGenBuffers(1, &dotIBO);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, dotIBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, enemyDotIndices.size() * sizeof(uint16_t),
			enemyDotIndices.data(), GL_STATIC_DRAW);

		GLint posLoc2 = glGetAttribLocation(uiProgram, "in_position");
		GLint colLoc2 = glGetAttribLocation(uiProgram, "in_color");
		glEnableVertexAttribArray(posLoc2);
		glVertexAttribPointer(posLoc2, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)0);
		glEnableVertexAttribArray(colLoc2);
		glVertexAttribPointer(
			colLoc2, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)sizeof(vec3));

		glDrawElements(GL_TRIANGLES, enemyDotIndices.size(), GL_UNSIGNED_SHORT, 0);

		glDeleteBuffers(1, &dotVBO);
		glDeleteBuffers(1, &dotIBO);
	}
  if (!registry.players.entities.empty()) {
		Entity playerEntity = registry.players.entities[0];
		Motion& playerMotion = registry.motions.get(playerEntity);
		vec2 playerPos = playerMotion.position;

		float dotSize = 5.0f;

		float playerDotX = (posX - 150) + (playerPos.x / (float)WINDOW_WIDTH_PX) * miniMapWidth;
		float playerDotY = (posY - miniMapHeight + 90)
			+ (playerPos.y / (float)WINDOW_HEIGHT_PX) * -miniMapHeight;

		std::vector<UIVertex> playerDotVertices
			= { { vec3(playerDotX - dotSize / 2, playerDotY - dotSize / 2, 0), vec3(0, 1, 0) },
				  { vec3(playerDotX + dotSize / 2, playerDotY - dotSize / 2, 0), vec3(0, 1, 0) },
				  { vec3(playerDotX + dotSize / 2, playerDotY + dotSize / 2, 0), vec3(0, 1, 0) },
				  { vec3(playerDotX - dotSize / 2, playerDotY + dotSize / 2, 0), vec3(0, 1, 0) } };
		std::vector<uint16_t> playerDotIndices = { 0, 1, 2, 2, 3, 0 };

		GLuint playerDotVBO, playerDotIBO;
		glGenBuffers(1, &playerDotVBO);
		glBindBuffer(GL_ARRAY_BUFFER, playerDotVBO);
		glBufferData(GL_ARRAY_BUFFER, playerDotVertices.size() * sizeof(UIVertex),
			playerDotVertices.data(), GL_STATIC_DRAW);

		glGenBuffers(1, &playerDotIBO);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, playerDotIBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, playerDotIndices.size() * sizeof(uint16_t),
			playerDotIndices.data(), GL_STATIC_DRAW);

		GLint posLoc = glGetAttribLocation(uiProgram, "in_position");
		GLint colLoc = glGetAttribLocation(uiProgram, "in_color");
		glEnableVertexAttribArray(posLoc);
		glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)0);
		glEnableVertexAttribArray(colLoc);
		glVertexAttribPointer(colLoc, 3, GL_FLOAT, GL_FALSE, sizeof(UIVertex), (void*)sizeof(vec3));

		glDrawElements(GL_TRIANGLES, playerDotIndices.size(), GL_UNSIGNED_SHORT, 0);

		glDeleteBuffers(1, &playerDotVBO);
		glDeleteBuffers(1, &playerDotIBO);
	}
}

void RenderSystem::drawIntroScreen()
{
    glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);
    gl_has_errors();

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    gl_has_errors();

    glUseProgram(m_font_shaderProgram);
    gl_has_errors();

    glBindVertexArray(m_font_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);


    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    std::string titleText = "UBC Roid";
    std::string promptText = "press space bar to start";
    std::string skipText = "press T to skip tutorial";
    std::string loadText = "press L to load saved file";

    float titleScale = 3.0f;
    float promptScale = 1.5f;

    float charWidthTitle = 20.0f * titleScale;
    float titleWidth = titleText.length() * charWidthTitle  + 70.0f;

    float titleX = (WINDOW_WIDTH_PX - titleWidth) / 2.0f;

    float menuStartX = WINDOW_WIDTH_PX / 2.0f - 400.0f;

    float titleY = WINDOW_HEIGHT_PX * 0.6f;
    float promptY = WINDOW_HEIGHT_PX * 0.4f;
    float skipY = promptY - 100.0f;
    float loadY = skipY - 100.0f;

    drawUIText(titleText, titleX, titleY, titleScale);
    drawUIText(promptText, menuStartX, promptY, promptScale);
    drawUIText(skipText, menuStartX, skipY, promptScale);
    drawUIText(loadText, menuStartX, loadY, promptScale);

    drawToScreen();

    glfwSwapBuffers(window);
    gl_has_errors();
}

void RenderSystem::drawCharacterSelectScreen()
{
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glBindVertexArray(m_font_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glm::mat4 trans = glm::mat4(1.0f);

    // // Character Selection title - larger and centered
    // renderText("Character Selection", 
    //            WINDOW_WIDTH_PX/2 - 230.0f, 
    //            WINDOW_HEIGHT_PX/2 - 150.0f, 
    //            1.2f, 
    //            glm::vec3(1.0f, 1.0f, 1.0f), 
    //            trans);

    renderText("Press 0 : male character", 
               WINDOW_WIDTH_PX/2 - 200.0f, 
               WINDOW_HEIGHT_PX/2, 
               0.7f, 
               glm::vec3(1.0f, 1.0f, 1.0f), 
               trans);

    renderText("Press 1 : female character", 
               WINDOW_WIDTH_PX/2 - 200.0f, 
               WINDOW_HEIGHT_PX/2 + 80.0f, 
               0.7f, 
               glm::vec3(1.0f, 1.0f, 1.0f), 
               trans);

    glfwSwapBuffers(window);
}

void RenderSystem::drawUIText(const std::string& text, float x, float y, float scale)
{
	glm::mat4 projection = glm::ortho(0.0f, static_cast<float>(WINDOW_WIDTH_PX), 
									0.0f, static_cast<float>(WINDOW_HEIGHT_PX));

	glm::vec3 textColor(1.0f, 1.0f, 1.0f);

	glm::mat4 trans = glm::mat4(1.0f);

	renderText(text, x, y, scale, textColor, trans);
}