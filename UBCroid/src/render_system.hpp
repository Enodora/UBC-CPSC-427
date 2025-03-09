#pragma once

#include <array>
#include <utility>

#include "common.hpp"
#include "tinyECS/components.hpp"
#include "tinyECS/tiny_ecs.hpp"

// Font
#include <ft2build.h>
#include FT_FREETYPE_H
#include <map>

// font character structure
struct Character
{
	unsigned int TextureID; // ID handle of the glyph texture
	glm::ivec2 Size;		// Size of glyph
	glm::ivec2 Bearing;		// Offset from baseline to left/top of glyph
	unsigned int Advance;	// Offset to advance to next glyph
	char character;
};

// System responsible for setting up OpenGL and for rendering all the
// visual entities in the game
class RenderSystem
{
	/**
	 * The following arrays store the assets the game will use. They are loaded
	 * at initialization and are assumed to not be modified by the render loop.
	 *
	 * Whenever possible, add to these lists instead of creating dynamic state
	 * it is easier to debug and faster to execute for the computer.
	 */
	std::array<GLuint, texture_count> texture_gl_handles;
	std::array<ivec2, texture_count> texture_dimensions;

	// Make sure these paths remain in sync with the associated enumerators.
	// Associated id with .obj path
	const std::vector<std::pair<GEOMETRY_BUFFER_ID, std::string>> mesh_paths = {
		std::pair<GEOMETRY_BUFFER_ID, std::string>(GEOMETRY_BUFFER_ID::CHICKEN, mesh_path("chicken.obj"))
		// specify meshes of other assets here
	};

	// Make sure these paths remain in sync with the associated enumerators (see TEXTURE_ASSET_ID).
	const std::array<std::string, texture_count> texture_paths = {
		textures_path("player/women/run-1.png"),
		textures_path("player/women/run-2.png"),
		textures_path("player/women/run-3.png"),
		textures_path("player/women/run-4.png"),
		textures_path("player/women/run-5.png"),
		textures_path("player/women/run-6.png"),
		textures_path("player/women/run-7.png"),
		textures_path("drone/cyberpunk/drone-1.png"),
		textures_path("towers/tower01.png"),
		textures_path("projectiles/gold_bubble.png"),
		textures_path("environment/black_box_60x60.png"),
		textures_path("environment/black_box_60x60.png"),
		textures_path("door/cyberpunk-door.png"), // here we should add door image
		textures_path("player/women/shoot.png"),
		textures_path("player/women/idle-1.png"),
		textures_path("player/women/idle-2.png"),
		textures_path("player/women/idle-3.png"),
		textures_path("player/women/jump-1.png"),
		textures_path("player/women/jump-2.png"),
		textures_path("player/women/jump-3.png"),
		textures_path("environment/background_skyline.png"),
	};

	std::array<GLuint, effect_count> effects;
	// Make sure these paths remain in sync with the associated enumerators.
	const std::array<std::string, effect_count> effect_paths = {
		shader_path("coloured"),
		shader_path("egg"),
		shader_path("chicken"),
		shader_path("textured"),
		shader_path("vignette")};

	std::array<GLuint, geometry_count> vertex_buffers;
	std::array<GLuint, geometry_count> index_buffers;
	std::array<Mesh, geometry_count> meshes;

public:
	// Initialize the window
	bool init(GLFWwindow *window);

	template <class T>
	void bindVBOandIBO(GEOMETRY_BUFFER_ID gid, std::vector<T> vertices, std::vector<uint16_t> indices);

	void initializeGlTextures();

	void initializeGlEffects();

	void initializeGlMeshes();

	Mesh &getMesh(GEOMETRY_BUFFER_ID id) { return meshes[(int)id]; };

	void initializeGlGeometryBuffers();

	// Initialize the screen texture used as intermediate render target
	// The draw loop first renders to this texture, then it is used for the vignette shader
	bool initScreenTexture();

	// Destroy resources associated to one or all entities created by the system
	~RenderSystem();

	// Draw all entities
	void draw();

	mat3 createProjectionMatrix();

	Entity get_screen_state_entity() { return screen_state_entity; }

	bool gl_compile_shader(GLuint shader);
	bool initFreeType(const std::string &font_filename, unsigned int font_default_size);
	void renderText(const std::string &text, float x, float y, float scale, const glm::vec3 &color);
	bool loadFontShader(const std::string &vertex_shader_name, const std::string &fragment_shader_name);

private:
	// Internal drawing functions for each entity type
	void drawGridLine(Entity entity, const mat3 &projection);
	void drawTexturedMesh(Entity entity, const mat3 &projection);
	void drawToScreen();

	// Window handle
	GLFWwindow *window;

	// Screen texture handles
	GLuint frame_buffer;
	GLuint off_screen_render_buffer_color;
	GLuint off_screen_render_buffer_depth;

	Entity screen_state_entity;

	std::map<char, Character> m_ftCharacters;
	GLuint m_font_shaderProgram;
	GLuint m_font_VAO;
	GLuint m_font_VBO;
};

bool loadEffectFromFile(
	const std::string &vs_path, const std::string &fs_path, GLuint &out_program);