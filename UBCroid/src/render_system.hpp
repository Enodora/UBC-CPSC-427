#pragma once

#include "common.hpp"
#include "tinyECS/components.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include <array>
#include <utility>

// System responsible for setting up OpenGL and for rendering all the
// visual entities in the game
class RenderSystem {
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
		std::pair<GEOMETRY_BUFFER_ID, std::string>(
			GEOMETRY_BUFFER_ID::CHICKEN, mesh_path("chicken.obj"))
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
		textures_path("drone/icy/drone-1.png"),
		textures_path("towers/tower01.png"),
		textures_path("projectiles/gold_bubble.png"),
		textures_path("environment/black_box_60x60.png"),
		textures_path("environment/Triangle.png"),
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
		textures_path("text/Text1.png"),
		textures_path("text/Text2.png"),
		textures_path("text/Text3.png"),
		textures_path("text/Text4.png"),
		textures_path("text/Text5.png"),
		textures_path("text/Text6.png"),
		textures_path("dog-walk/tile052.png"),
		textures_path("dog-walk/tile053.png"),
		textures_path("dog-walk/tile054.png"),
		textures_path("dog-walk/tile055.png"),
		textures_path("dog-walk/tile056.png"),
		textures_path("dog-walk/tile057.png"),
		textures_path("dog-walk/tile058.png"),
		textures_path("dog-walk/tile059.png"),
		textures_path("dog-walk/tile060.png"),
		textures_path("dog-walk/tile061.png"),
		textures_path("dog-walk/tile062.png"),
		textures_path("dog-walk/tile063.png"),
		textures_path("dog-projectile/tile013.png"),
		textures_path("dog-shoot/tile000.png"),
		textures_path("dog-shoot/tile001.png"),
		textures_path("dog-shoot/tile002.png"),
		textures_path("dog-shoot/tile003.png"),
		textures_path("dog-shoot/tile004.png"),
		textures_path("dog-shoot/tile005.png"),
		textures_path("dog-shoot/tile006.png"),
		textures_path("dog-shoot/tile007.png"),
		textures_path("dog-shoot/tile008.png"),
		textures_path("text/reload-text.png"),
		textures_path("maps/level-one-map.png"),
		textures_path("environment/cyberpunk-bg.png"),
		textures_path("environment/cyberpunk-bg-2.png"),
		textures_path("environment/underwater-bg.png"),
		textures_path("environment/cyberpunk-bg-3.png"),
		textures_path("items/power-up1.png"),
		textures_path("maps/level-two-map.png"),
		textures_path("items/bubble.png"),
		textures_path("items/health-pack.png"),
		textures_path("buffs/strength.png"),
		textures_path("buffs/agility.png"),
		textures_path("buffs/invisibility.png"),
		textures_path("environment/desert-bg.png"),
		textures_path("effects/fire-red.png"),
		textures_path("effects/fire-black.png"),
		textures_path("environment/brick-desert.png"),
		textures_path("environment/brick-underwater.png"),
		textures_path("text/biomes.png"),
		textures_path("text/cyberpunk.png"),
		textures_path("text/ocean.png"),
		textures_path("text/desert.png"),
		textures_path("items/key.png"),
		textures_path("text/all-keys.png"),
		textures_path("text/still-enemies.png"),
		textures_path("maps/level-two-new-map.png"),
		textures_path("maps/level-three-map.png"),
		textures_path("maps/level-desert-map.png"),
		textures_path("maps/level-water-map.png"),
		textures_path("text/buffs.png"),
		textures_path("text/keys.png"),
		textures_path("player/men/Run1.png"),
		textures_path("player/men/Run2.png"),
		textures_path("player/men/Run3.png"),
		textures_path("player/men/Run4.png"),
		textures_path("player/men/Run5.png"),
		textures_path("player/men/Run6.png"),
		textures_path("player/men/Run7.png"),
		textures_path("player/men/Idle1.png"),
		textures_path("player/men/Idle2.png"),
		textures_path("player/men/Idle3.png"),
		textures_path("player/men/Jump1.png"),
		textures_path("player/men/Jump2.png"),
		textures_path("player/men/Jump3.png"),
		textures_path("player/men/Shoot1.png"),
	};

	std::array<GLuint, effect_count> effects;
	// Make sure these paths remain in sync with the associated enumerators.
	const std::array<std::string, effect_count> effect_paths
		= { shader_path("coloured"), shader_path("egg"), shader_path("chicken"),
			  shader_path("textured"), shader_path("vignette"), shader_path("env") };

	std::array<GLuint, geometry_count> vertex_buffers;
	std::array<GLuint, geometry_count> index_buffers;
	std::array<Mesh, geometry_count> meshes;

public:
	// Initialize the window
	bool init(GLFWwindow* window);

	template <class T>
	void bindVBOandIBO(
		GEOMETRY_BUFFER_ID gid, std::vector<T> vertices, std::vector<uint16_t> indices);

	void initializeGlTextures();

	void initializeGlEffects();

	void initializeGlMeshes();

	Mesh& getMesh(GEOMETRY_BUFFER_ID id) { return meshes[(int)id]; };

	void initializeGlGeometryBuffers();

	// Initialize the screen texture used as intermediate render target
	// The draw loop first renders to this texture, then it is used for the vignette shader
	bool initScreenTexture();

	// Destroy resources associated to one or all entities created by the system
	~RenderSystem();

	// Draw all entities
	void draw(std::vector<vec2> env_positions, std::vector<vec2> env_sizes, int levelIndex,
		std::string biomeType, int elapsed_ms);

	// TODO: uncomment when healthbar is fixed
	// This is for camera tracking
	void setCamera(const vec2& camPos, float zoomLevel)
	{
		cameraPos = camPos;
		zoom = zoomLevel;
	}

	mat3 createProjectionMatrix();

	Entity get_screen_state_entity() { return screen_state_entity; }

	void drawUIPlayerHealthBar(float healthFraction);

	void drawUIBossHealthBar(float healthFraction);

	void drawUIPlayerBuffSprite(ITEM_EFFECT effect);

	int render_minimap_counter = 1000;

private:
	// Internal drawing functions for each entity type
	void drawGridLine(Entity entity, const mat3& projection);
	void drawEnvBlocks(
		const std::vector<vec2>& positions, const std::vector<vec2>& sizes, const mat3& projection);
	void drawTexturedMesh(Entity entity, const mat3& projection);
	void drawToScreen();
	void drawUIAmmoCount();
	void drawFireCount();
	void drawText(const std::string& text, vec2 pos, vec2 charSize);
	void drawMiniMap(int levelIndex, std::string biome, int elapsed_ms);

	// Window handle
	GLFWwindow* window;

	// Screen texture handles
	GLuint frame_buffer;
	GLuint off_screen_render_buffer_color;
	GLuint off_screen_render_buffer_depth;

	Entity screen_state_entity;

	// TODO: uncomment when healthbar is fixed
	// This is for camera tracking
	vec2 cameraPos = vec2(0, 0);
	float zoom = 2.0f;
};

bool loadEffectFromFile(
	const std::string& vs_path, const std::string& fs_path, GLuint& out_program);
