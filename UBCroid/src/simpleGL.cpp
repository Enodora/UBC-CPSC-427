// /*
//  * SimpleGL - a simple OpenGL 'hello triangle'
//  */
// #define GL3W_IMPLEMENTATION
// #include <gl3w.h>

// // glfw (OpenGL)
// #define NOMINMAX
// #include <GLFW/glfw3.h>

// // matrices
// #include <glm/glm.hpp>
// #include <glm/gtc/matrix_transform.hpp>
// #include <glm/gtc/type_ptr.hpp>

// // for texture image load
// #define STB_IMAGE_IMPLEMENTATION
// #include "stb_image.h"

// // fonts
// #include <ft2build.h>
// #include FT_FREETYPE_H
// #include <map> // map of character textures

// #include <iostream>
// #include <assert.h>
// #include <fstream> // for ifstream
// #include <sstream> // for ostringstream

// #include "../ext/project_path.hpp" // built by CMake, contains project path

// // font character structure
// struct Character
// {
// 	unsigned int TextureID; // ID handle of the glyph texture
// 	glm::ivec2 Size;		// Size of glyph
// 	glm::ivec2 Bearing;		// Offset from baseline to left/top of glyph
// 	unsigned int Advance;	// Offset to advance to next glyph
// 	char character;
// };

// std::string readShaderFile(const std::string &filename)
// {
// 	std::cout << "Loading shader filename: " << filename << std::endl;

// 	std::ifstream ifs(filename);

// 	if (!ifs.good())
// 	{
// 		std::cerr << "ERROR: invalid filename loading shader from file: " << filename << std::endl;
// 		return "";
// 	}

// 	std::ostringstream oss;
// 	oss << ifs.rdbuf();
// 	std::cout << oss.str() << std::endl;
// 	return oss.str();
// }

// class GLWindow
// {
// private:
// 	int m_window_width_px;
// 	int m_window_height_px;

// 	bool m_close_window = false;

// public:
// 	GLFWwindow *window;
// 	float rotation = 0.0f;

// 	GLWindow()
// 	{
// 		// use default values
// 		m_window_width_px = 640;
// 		m_window_height_px = 480;
// 		window = create_window();
// 	}

// 	GLWindow(int window_width_px, int window_height_px)
// 		: m_window_width_px(window_width_px), m_window_height_px(window_height_px)
// 	{
// 		window = create_window();
// 	}

// 	~GLWindow()
// 	{
// 		if (window)
// 		{
// 			// close and release the window
// 			glfwDestroyWindow(window);
// 		}
// 	}

// 	int window_width_px() { return m_window_width_px; }
// 	int window_height_px() { return m_window_height_px; }

// 	GLFWwindow *create_window()
// 	{
// 		// init GLFW first
// 		if (!glfwInit())
// 		{
// 			std::cerr << "ERROR: Failed to initialize GLFW" << std::endl;
// 			return nullptr;
// 		}

// 		// OpenGL config -- version 3.3 core
// 		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
// 		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
// 		glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
// 		glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GL_TRUE);
// 		glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);

// 		// create the window
// 		window = glfwCreateWindow(m_window_width_px, m_window_height_px, "simpleGL", nullptr, nullptr);
// 		if (window == nullptr)
// 		{
// 			std::cerr << "ERROR: Failed to glfwCreateWindow" << std::endl;
// 			// glfwTerminate();
// 			return nullptr;
// 		}

// 		// register calls for key presses
// 		// Setting callbacks to member functions (that's why the redirect is needed)
// 		// Input is handled using GLFW, for more info see
// 		// http://www.glfw.org/docs/latest/input_guide.html
// 		glfwSetWindowUserPointer(window, this);
// 		auto key_redirect = [](GLFWwindow *wnd, int _0, int _1, int _2, int _3)
// 		{ ((GLWindow *)glfwGetWindowUserPointer(wnd))->on_key(_0, _1, _2, _3); };
// 		glfwSetKeyCallback(window, key_redirect);

// 		return window;
// 	}

// 	bool shouldClose()
// 	{
// 		return bool(glfwWindowShouldClose(window)) || m_close_window;
// 	}

// 	void on_key(int key, int, int action, int mod)
// 	{

// 		(void)mod; // remove unused warning

// 		// ESC key to exit
// 		if (action == GLFW_RELEASE && key == GLFW_KEY_ESCAPE)
// 		{
// 			std::cout << "INFO: ESC key pressed, close window" << std::endl;
// 			m_close_window = true;
// 		}

// 		if (key == GLFW_KEY_R)
// 		{
// 			std::cout << "rotation: " << rotation << std::endl;
// 			rotation += 5.0f;
// 			if (rotation > 360.0f)
// 				rotation = 0.0f;
// 		}
// 	}
// };

// class GLRender
// {

// private:
// 	GLuint m_shaderProgram;
// 	GLuint m_VAO;
// 	GLuint m_VBO;
// 	GLuint m_dirt_texture;

// 	// font elements
// 	std::map<char, Character> m_ftCharacters;
// 	GLuint m_font_shaderProgram;
// 	GLuint m_font_VAO;
// 	GLuint m_font_VBO;

// public:
// 	~GLRender()
// 	{
// 		// clean up
// 		glDeleteTextures(1, &m_dirt_texture);
// 		glDeleteProgram(m_shaderProgram);
// 		glDeleteBuffers(1, &m_VBO);
// 		glDeleteBuffers(1, &m_VAO);
// 	}

// 	/* TODO: init fonts */
// 	bool fontInit(GLWindow &window, const std::string &font_filename, unsigned int font_default_size)
// 	{

// 		// read in our shader files
// 		std::string vertexShaderSource = readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/font.vs.glsl"));
// 		std::string fragmentShaderSource = readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/font.fs.glsl"));
// 		const char *vertexShaderSource_c = vertexShaderSource.c_str();
// 		const char *fragmentShaderSource_c = fragmentShaderSource.c_str();

// 		// enable blending or you will just get solid boxes instead of text
// 		glEnable(GL_BLEND);
// 		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

// 		// font buffer setup
// 		glGenVertexArrays(1, &m_font_VAO);
// 		glGenBuffers(1, &m_font_VBO);

// 		// font vertex shader
// 		unsigned int font_vertexShader;
// 		font_vertexShader = glCreateShader(GL_VERTEX_SHADER);
// 		glShaderSource(font_vertexShader, 1, &vertexShaderSource_c, NULL);
// 		glCompileShader(font_vertexShader);

// 		// font fragement shader
// 		unsigned int font_fragmentShader;
// 		font_fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
// 		glShaderSource(font_fragmentShader, 1, &fragmentShaderSource_c, NULL);
// 		glCompileShader(font_fragmentShader);

// 		// font shader program
// 		m_font_shaderProgram = glCreateProgram();
// 		glAttachShader(m_font_shaderProgram, font_vertexShader);
// 		glAttachShader(m_font_shaderProgram, font_fragmentShader);
// 		glLinkProgram(m_font_shaderProgram);

// 		// apply orthographic projection matrix for font, i.e., screen space
// 		glUseProgram(m_font_shaderProgram);
// 		glm::mat4 projection = glm::ortho(0.0f, static_cast<float>(window.window_width_px()), 0.0f, static_cast<float>(window.window_height_px()));
// 		GLint project_location = glGetUniformLocation(m_font_shaderProgram, "projection");
// 		assert(project_location > -1);
// 		std::cout << "project_location: " << project_location << std::endl;
// 		glUniformMatrix4fv(project_location, 1, GL_FALSE, glm::value_ptr(projection));

// 		// clean up shaders
// 		glDeleteShader(font_vertexShader);
// 		glDeleteShader(font_fragmentShader);

// 		// init FreeType fonts
// 		FT_Library ft;
// 		if (FT_Init_FreeType(&ft))
// 		{
// 			std::cerr << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
// 			return false;
// 		}

// 		FT_Face face;
// 		if (FT_New_Face(ft, font_filename.c_str(), 0, &face))
// 		{
// 			std::cerr << "ERROR::FREETYPE: Failed to load font: " << font_filename << std::endl;
// 			return false;
// 		}

// 		// extract a default size
// 		FT_Set_Pixel_Sizes(face, 0, font_default_size);

// 		// disable byte-alignment restriction in OpenGL
// 		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

// 		// load each of the chars - note only first 128 ASCII chars
// 		for (unsigned char c = (unsigned char)0; c < (unsigned char)128; c++)
// 		{
// 			// load character glyph
// 			if (FT_Load_Char(face, c, FT_LOAD_RENDER))
// 			{
// 				std::cerr << "ERROR::FREETYTPE: Failed to load Glyph" << std::endl;
// 				continue;
// 			}

// 			// generate texture
// 			unsigned int texture;
// 			glGenTextures(1, &texture);
// 			glBindTexture(GL_TEXTURE_2D, texture);

// 			// std::cout << "texture: " << c << " = " << texture << std::endl;

// 			glTexImage2D(
// 				GL_TEXTURE_2D,
// 				0,
// 				GL_RED,
// 				face->glyph->bitmap.width,
// 				face->glyph->bitmap.rows,
// 				0,
// 				GL_RED,
// 				GL_UNSIGNED_BYTE,
// 				face->glyph->bitmap.buffer);

// 			// set texture options
// 			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
// 			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
// 			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
// 			glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

// 			// now store character for later use
// 			Character character = {
// 				texture,
// 				glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
// 				glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
// 				static_cast<unsigned int>(face->glyph->advance.x),
// 				(char)c};
// 			m_ftCharacters.insert(std::pair<char, Character>(c, character));
// 		}
// 		glBindTexture(GL_TEXTURE_2D, 0);

// 		// clean up
// 		FT_Done_Face(face);
// 		FT_Done_FreeType(ft);

// 		// bind buffers
// 		glBindVertexArray(m_font_VAO);
// 		glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
// 		glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
// 		glEnableVertexAttribArray(0);
// 		glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);

// 		// release buffers
// 		glBindBuffer(GL_ARRAY_BUFFER, 0);
// 		glBindVertexArray(0);

// 		return true;
// 	}
// 	/**/

// 	void init(GLWindow &window)
// 	{

// 		// define our triangle
// 		float vertices[] = {
// 			0.5f, 0.5f, 0.0f, 1.0f, 1.0f,  // top right
// 			0.5f, -0.5f, 0.0f, 1.0f, 0.0f, // bottom right
// 			-0.5f, 0.5f, 0.0f, 0.0f, 1.0f, // top left

// 			// second triangle
// 			0.5f, -0.5f, 0.0f, 1.0f, 0.0f,	// bottom right
// 			-0.5f, -0.5f, 0.0f, 0.0f, 0.0f, // bottom left
// 			-0.5f, 0.5f, 0.0f, 0.0f, 1.0f,	// top left
// 		};

// 		// read in our shader files
// 		std::string vertexShaderSource = readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/triangle.vs.glsl"));
// 		std::string fragmentShaderSource = readShaderFile(PROJECT_SOURCE_DIR + std::string("shaders/triangle.fs.glsl"));
// 		const char *vertexShaderSource_c = vertexShaderSource.c_str();
// 		const char *fragmentShaderSource_c = fragmentShaderSource.c_str();

// 		// create a VAO
// 		glGenVertexArrays(1, &m_VAO);

// 		// create a VBO
// 		glGenBuffers(1, &m_VBO);

// 		// create and compile our vertex shader
// 		unsigned int vertexShader;
// 		vertexShader = glCreateShader(GL_VERTEX_SHADER);
// 		glShaderSource(vertexShader, 1, &vertexShaderSource_c, NULL);
// 		glCompileShader(vertexShader);

// 		// create and compile our fragment shader
// 		unsigned int fragmentShader;
// 		fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
// 		glShaderSource(fragmentShader, 1, &fragmentShaderSource_c, NULL);
// 		glCompileShader(fragmentShader);

// 		// (bad) example of error checking
// 		/**/
// 		GLint fs_compile_result;
// 		glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &fs_compile_result);
// 		if (fs_compile_result != GL_TRUE)
// 		{
// 			std::cerr << "ERROR: fragment shader compiler error " << std::endl;

// 			char errBuff[1024];
// 			int bufLen = 0;
// 			glGetShaderInfoLog(fragmentShader, 1024, &bufLen, errBuff);
// 			std::cout << "fragShaderInfo: " << errBuff << std::endl;
// 			assert(bufLen == 0);
// 		}
// 		/**/

// 		// create our shader program and link in shaders
// 		m_shaderProgram = glCreateProgram();
// 		glAttachShader(m_shaderProgram, vertexShader);
// 		glAttachShader(m_shaderProgram, fragmentShader);
// 		glLinkProgram(m_shaderProgram);

// 		// clean up shaders
// 		glDeleteShader(vertexShader);
// 		glDeleteShader(fragmentShader);

// 		// bind the VAO before binding the buffer
// 		glBindVertexArray(m_VAO);

// 		// create texture
// 		glGenTextures(1, &m_dirt_texture);
// 		glBindTexture(GL_TEXTURE_2D, m_dirt_texture);

// 		// load the texture image
// 		stbi_set_flip_vertically_on_load(true);

// 		int w, h, nChannels;
// 		unsigned char *data = stbi_load(
// 			std::string(PROJECT_SOURCE_DIR + std::string("data/textures/dirt_grass.png")).c_str(),
// 			&w, &h, &nChannels, 0);

// 		assert(w > 0 && h > 0);

// 		if (data)
// 		{
// 			glTexImage2D(
// 				GL_TEXTURE_2D, 0, GL_RGBA,
// 				w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
// 				data);
// 			glGenerateMipmap(GL_TEXTURE_2D);
// 		}
// 		else
// 		{
// 			std::cerr << "ERROR: failed to load texture" << std::endl;
// 		}

// 		stbi_image_free(data);

// 		// copy our vertices array into a buffer (VBO) for OpenGL to use
// 		glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
// 		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

// 		// set up the vertex attributes pointers
// 		// 0 = location (see vertex shader); 3 = vec3 [# vertices]; float type
// 		// GL_FALSE = don't normalize; 3 * sizeof = stride; 0 = offset in buffer
// 		unsigned int stride = (3 + 2) * sizeof(float);
// 		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void *)0);
// 		// enable the first attribute in the vertex shader (location = 0)
// 		glEnableVertexAttribArray(0);

// 		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void *)(3 * sizeof(float)));
// 		glEnableVertexAttribArray(1);
// 	}

// 	void render(GLWindow &window, const glm::mat4 &trans)
// 	{

// 		// draw our triangles - moved here b/c we have more than one shader program
// 		glUseProgram(m_shaderProgram);

// 		// find our transformation location
// 		unsigned int transformLoc =
// 			glGetUniformLocation(m_shaderProgram, "transform");
// 		glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(trans));

// 		glm::vec4 color = glm::vec4(0.0, 1.0, 1.0, 1.0);
// 		unsigned int ourColor =
// 			glGetUniformLocation(m_shaderProgram, "ourColor");
// 		glUniform4fv(ourColor, 1, glm::value_ptr(color));

// 		// bind to the correct texture (esp. after adding fonts)
// 		glBindTexture(GL_TEXTURE_2D, m_dirt_texture);

// 		glBindVertexArray(m_VAO);
// 		glDrawArrays(GL_TRIANGLES, 0, 6);
// 	}

// 	/**/
// 	void renderText(std::string text, float x, float y, float scale, const glm::vec3 &color, const glm::mat4 &trans)
// 	{
// 		// TODO: use program, load variables, bind to VAO, then iterate thru chars

// 		// activate the shader program
// 		glUseProgram(m_font_shaderProgram);

// 		// get shader uniforms
// 		GLint textColor_location =
// 			glGetUniformLocation(m_font_shaderProgram, "textColor");
// 		glUniform3f(textColor_location, color.x, color.y, color.z);

// 		GLint transformLoc =
// 			glGetUniformLocation(m_font_shaderProgram, "transform");
// 		glUniformMatrix4fv(transformLoc, 1, GL_FALSE, glm::value_ptr(trans));

// 		glBindVertexArray(m_font_VAO);

// 		// iterate through all characters
// 		std::string::const_iterator c;
// 		for (c = text.begin(); c != text.end(); c++)
// 		{
// 			Character ch = m_ftCharacters[*c];

// 			float xpos = x + ch.Bearing.x * scale;
// 			float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;

// 			float w = ch.Size.x * scale;
// 			float h = ch.Size.y * scale;
// 			// update VBO for each character
// 			float vertices[6][4] = {
// 				{xpos, ypos + h, 0.0f, 0.0f},
// 				{xpos, ypos, 0.0f, 1.0f},
// 				{xpos + w, ypos, 1.0f, 1.0f},

// 				{xpos, ypos + h, 0.0f, 0.0f},
// 				{xpos + w, ypos, 1.0f, 1.0f},
// 				{xpos + w, ypos + h, 1.0f, 0.0f}};

// 			// render glyph texture over quad
// 			glBindTexture(GL_TEXTURE_2D, ch.TextureID);
// 			// std::cout << "binding texture: " << ch.character << " = " << ch.TextureID << std::endl;

// 			// update content of VBO memory
// 			glBindBuffer(GL_ARRAY_BUFFER, m_font_VBO);
// 			glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
// 			glBindBuffer(GL_ARRAY_BUFFER, 0);

// 			// render quad
// 			glDrawArrays(GL_TRIANGLES, 0, 6);

// 			// now advance cursors for next glyph (note that advance is number of 1/64 pixels)
// 			x += (ch.Advance >> 6) * scale; // bitshift by 6 to get value in pixels (2^6 = 64)
// 		}
// 		glBindVertexArray(0);
// 		glBindTexture(GL_TEXTURE_2D, 0);
// 	}
// 	/**/
// };

// int main(int argc, char *argv[])
// {
// 	std::cout << "simpleGL" << std::endl;

// 	// create the window and size it
// 	GLWindow glWindow(1024, 768);

// 	glfwMakeContextCurrent(glWindow.window);
// 	// glfwSwapInterval(1); // vsync

// 	// Load OpenGL function pointers... before we render or you will segfault below...
// 	const int is_fine = gl3w_init();
// 	assert(is_fine == 0);

// 	// viewport - necessary if we allow re-sizing of window, which we do not
// 	glViewport(0, 0, glWindow.window_width_px(), glWindow.window_width_px());

// 	GLuint frame_buffer;
// 	frame_buffer = 0;
// 	glBindFramebuffer(GL_FRAMEBUFFER, frame_buffer);

// 	// check if the pixel buffer is as expected... apparently not the case for some high DPI displays (ex. Retina Display on Macbooks)
// 	// https://stackoverflow.com/questions/36672935/why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-value
// 	int frame_buffer_width_px, frame_buffer_height_px;
// 	glfwGetFramebufferSize(glWindow.window, &frame_buffer_width_px, &frame_buffer_height_px); // Note, this will be 2x the resolution given to glfwCreateWindow on Mac Retina displays
// 	if (frame_buffer_width_px != glWindow.window_width_px())
// 	{
// 		std::cerr << "WARNING: retina display! https://stackoverflow.com/questions/36672935/why-retina-screen-coordinate-value-is-twice-the-value-of-pixel-value" << std::endl;
// 		std::cerr << "glfwGetFramebufferSize = " << frame_buffer_width_px << ", " << frame_buffer_height_px << std::endl;
// 		std::cerr << "window width_height = " << glWindow.window_width_px() << ", " << glWindow.window_height_px() << std::endl;
// 	}

// 	// create our renderer
// 	GLRender render;
// 	render.init(glWindow);

// 	// TODO: setup fonts
// 	std::string font_filename = PROJECT_SOURCE_DIR +
// 								std::string("data/fonts/Kenney_Pixel_Square.ttf");
// 	unsigned int font_default_size = 48;
// 	render.fontInit(glWindow, font_filename, font_default_size);
// 	glm::vec3 font_color = glm::vec3(0.0, 0.0, 1.0);
// 	glm::mat4 font_trans = glm::mat4(1.0f);

// 	// transformation matrix
// 	glm::mat4 trans = glm::mat4(1.0f);
// 	// trans = glm::rotate(trans, glm::radians(90.0f), glm::vec3(0.0, 0.0, 1.0));

// 	// game loop
// 	while (!glWindow.shouldClose())
// 	{

// 		// we must poll for event or the window will stop responding
// 		glfwPollEvents();

// 		// apply transformations
// 		trans = glm::mat4(1.0f);
// 		trans = glm::rotate(trans, glm::radians(glWindow.rotation), glm::vec3(0.0, 0.0, 1.0));
// 		//		trans = glm::scale(trans, glm::vec3(0.25, 1.0, 1.0));
// 		trans = glm::translate(trans, glm::vec3(0.0, -0.5, 0.0));

// 		// clear the screen (RGB)
// 		glClearColor((255 / 255.0f), (255 / 255.0f), (255 / 255.0f), 1.0f);
// 		glClear(GL_COLOR_BUFFER_BIT);

// 		// render - game first, font second (draw on top)
// 		render.render(glWindow, trans);

// 		// TODO: renderText
// 		font_trans = trans;
// 		render.renderText("test", 150.0f, 0.0f, 1.0f, font_color, font_trans);

// 		glfwSwapBuffers(glWindow.window);
// 	}

// 	// clean up
// 	glDeleteFramebuffers(1, &frame_buffer);

// 	return 1;
// }