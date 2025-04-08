#pragma once

#include "common.hpp"
#include "readShaderFile.hpp"
#include "tinyECS/components.hpp"
#include "tinyECS/tiny_ecs.hpp"
#include <array>
#include <map>
#include <utility>

#include <ft2build.h>
#include <glm/gtc/type_ptr.hpp>
#include FT_FREETYPE_H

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
		textures_path("enemy/alien-enemy-flying1.png"),
		textures_path("enemy/ghost-halo-1.png"),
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
		textures_path("maps/level-six-map.png"),
		textures_path("maps/level-seven-map.png"),
		textures_path("maps/level-eight-map.png"),
		textures_path("maps/level-nine-map.png"),
		textures_path("maps/level-ten-map.png"),
		textures_path("maps/level-eleven-map.png"),
		textures_path("text/save.png"),
		textures_path("text/enemies.png"),
		textures_path("items/bubble-1.png"),
		textures_path("items/bubble-2.png"),
		textures_path("items/bubble-3.png"),
		textures_path("environment/game-over-screen.png"),
		textures_path("environment/victory-screen.png"),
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

	void drawIntroScreen();
	void drawCharacterSelectScreen();
	void drawUIText(const std::string& text, float x, float y, float scale);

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

	std::map<char, Character> m_ftCharacters;
	GLuint m_font_shaderProgram;
	GLuint m_font_VAO;
	GLuint m_font_VBO;

	bool is_shader_error(unsigned int shader, std::string& shader_name)
	{

		GLint fs_compile_result;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &fs_compile_result);
		if (fs_compile_result != GL_TRUE) {
			std::cerr << "ERROR: shader compiler error for shader: " << shader_name << std::endl;

			char errBuff[1024];
			int bufLen = 0;
			glGetShaderInfoLog(shader, 1024, &bufLen, errBuff);
			std::cout << "Shader error info: " << errBuff << std::endl;
			assert(bufLen == 0);
			return true;
		} else {
			std::cout << "No error with shader: " << shader_name << std::endl;
			return false;
		}
	}

	bool fontInit(
		GLFWwindow& window, const std::string& font_filename, unsigned int font_default_size)
	{

		// read in our shader files
		std::string fontVertexShaderSource
			= readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/font.vs.glsl"));
		std::string fontFragmentShaderSource
			= readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/font.fs.glsl"));
		const char* fontVertexShaderSource_c = fontVertexShaderSource.c_str();
		const char* fontFragmentShaderSource_c = fontFragmentShaderSource.c_str();

		// enable blending or you will just get solid boxes instead of text
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		// font buffer setup
		glGenVertexArrays(1, &m_font_VAO);
		glGenBuffers(1, &m_font_VBO);

		// font vertex shader
		unsigned int font_vertexShader;
		font_vertexShader = glCreateShader(GL_VERTEX_SHADER);
		glShaderSource(font_vertexShader, 1, &fontVertexShaderSource_c, NULL);
		glCompileShader(font_vertexShader);

		std::string fontVertexShaderName = "font_vertexShader";
		// simple example of error checking
		if (is_shader_error(font_vertexShader, fontVertexShaderName)) {
			assert("ERROR: font vertex shader error");
		}

		// font fragement shader
		unsigned int font_fragmentShader;
		font_fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
		glShaderSource(font_fragmentShader, 1, &fontFragmentShaderSource_c, NULL);
		glCompileShader(font_fragmentShader);

		std::string fontFragmentShaderName = "font_fragmentShader";
		// simple example of error checking
		if (is_shader_error(font_fragmentShader, fontFragmentShaderName)) {
			assert("ERROR: font fragment shader error");
		}

		// font shader program
		m_font_shaderProgram = glCreateProgram();
		glAttachShader(m_font_shaderProgram, font_vertexShader);
		glAttachShader(m_font_shaderProgram, font_fragmentShader);
		glLinkProgram(m_font_shaderProgram);

		// apply projection matrix for font
		glUseProgram(m_font_shaderProgram);
		glm::mat4 projection = glm::ortho(
			0.0f, static_cast<float>(WINDOW_WIDTH_PX), 0.0f, static_cast<float>(WINDOW_HEIGHT_PX));
		GLint project_location = glGetUniformLocation(m_font_shaderProgram, "projection");
		assert(project_location > -1);
		std::cout << "project_location: " << project_location << std::endl;
		glUniformMatrix4fv(project_location, 1, GL_FALSE, glm::value_ptr(projection));

		// clean up shaders
		glDeleteShader(font_vertexShader);
		glDeleteShader(font_fragmentShader);

		// init FreeType fonts
		FT_Library ft;
		if (FT_Init_FreeType(&ft)) {
			std::cerr << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
			return false;
		}

		FT_Face face;
		if (FT_New_Face(ft, font_filename.c_str(), 0, &face)) {
			std::cerr << "ERROR::FREETYPE: Failed to load font: " << font_filename << std::endl;
			return false;
		}

		// extract a default size
		FT_Set_Pixel_Sizes(face, 0, font_default_size);

		// disable byte-alignment restriction in OpenGL
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

		// load each of the chars - note only first 128 ASCII chars
		for (unsigned char c = (unsigned char)0; c < (unsigned char)128; c++) {
			// load character glyph
			if (FT_Load_Char(face, c, FT_LOAD_RENDER)) {
				std::cerr << "ERROR::FREETYTPE: Failed to load Glyph " << c << std::endl;
				continue;
			}

			// generate texture
			unsigned int texture;
			glGenTextures(1, &texture);
			glBindTexture(GL_TEXTURE_2D, texture);

			std::cout << "texture: " << c << " = " << texture << std::endl;

			glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, face->glyph->bitmap.width,
				face->glyph->bitmap.rows, 0, GL_RED, GL_UNSIGNED_BYTE, face->glyph->bitmap.buffer);

			// set texture options
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

			// now store character for later use
			Character character
				= { texture, glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
					  glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
					  static_cast<unsigned int>(face->glyph->advance.x), (char)c };
			m_ftCharacters.insert(std::pair<char, Character>(c, character));
		}
		glBindTexture(GL_TEXTURE_2D, 0);

		// clean up
		FT_Done_Face(face);
		FT_Done_FreeType(ft);

		// bind buffers
		glBindVertexArray(m_font_VAO);
		glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
		glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);

		// release buffers
		// glBindBuffer(GL_ARRAY_BUFFER, 0);
		// glBindVertexArray(0);

		return true;
	}

	void renderText(std::string text, float x, float y, float scale, const glm::vec3& color,
		const glm::mat4& trans)
	{
		// activate corresponding render state
		glUseProgram(m_font_shaderProgram);

		glEnable(GL_BLEND);

		GLint textColor_location = glGetUniformLocation(m_font_shaderProgram, "textColor");
		assert(textColor_location > -1);
		// std::cout << "textColor_location: " << textColor_location << std::endl;
		glUniform3f(textColor_location, color.x, color.y, color.z);

		auto transformLoc = glGetUniformLocation(m_font_shaderProgram, "transform");
		// std::cout << "transformLoc: " << transformLoc << std::endl;
		assert(transformLoc > -1);
		glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(trans));

		glBindVertexArray(m_font_VAO);

		// iterate through each character
		std::string::const_iterator c;
		for (c = text.begin(); c != text.end(); c++) {
			Character ch = m_ftCharacters[*c];

			float xpos = x + ch.Bearing.x * scale;
			float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;

			float w = ch.Size.x * scale;
			float h = ch.Size.y * scale;

			float vertices[6][4] = { { xpos, ypos + h, 0.0f, 0.0f }, { xpos, ypos, 0.0f, 1.0f },
				{ xpos + w, ypos, 1.0f, 1.0f },

				{ xpos, ypos + h, 0.0f, 0.0f }, { xpos + w, ypos, 1.0f, 1.0f },
				{ xpos + w, ypos + h, 1.0f, 0.0f } };

			// render glyph texture over quad
			glBindTexture(GL_TEXTURE_2D, ch.TextureID);
			// std::cout << "binding texture: " << ch.character << " = " << ch.TextureID <<
			// std::endl;

			// update content of VBO memory
			glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
			glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
			glBindBuffer(GL_ARRAY_BUFFER, 0);

			// render quad
			glDrawArrays(GL_TRIANGLES, 0, 6);

			// advance to next glyph (note that advance is number of 1/64 pixels)
			x += (ch.Advance >> 6) * scale; // bitshift by 6 to get value in pixels (2^6 = 64)
		}
		// glBindVertexArray(0);
		// glBindTexture(GL_TEXTURE_2D, 0);
	}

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
