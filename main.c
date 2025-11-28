#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdbool.h>

#define MODEL_IMPLEMENTATION
#include "model.h"
#define UTIL_IMPLEMENTATION
#include "util.h"
#define GEOMETRY_IMPLEMENTATION
#include "geometry.h"

#define WALK_FRONT		0x01
#define WALK_BACK  		0x02
#define STRAFE_RIGHT	0x04
#define STRAFE_LEFT		0x08

#define CAMERA_SPEED	400.0f

int width  	 = 640;
int height 	 = 480;

GLFWwindow	 *init(int width, int height, const char *title);
void		 processInput(GLFWwindow *window, float dt);
void		 onFrameBufferSizeChange(GLFWwindow *window, int width, int height);
int			 compileShaders(const char *vertFilepath, const char *fragFilepath,
							unsigned int *shaderProg);
void		 handleCursorMove(GLFWwindow* window, double xpos, double ypos);
uint64_t	 handle_input(uint64_t state, uint64_t input, int action);
void		 handleKeyInput(GLFWwindow* window, int key, int scancode, int action,
							int mods);

typedef struct {
	float pitch, yaw, roll;
	vec4 position;
} camera_t;

typedef uint64_t user_input_t;

camera_t camera = {
	.pitch		= 0.0f,
	.yaw		= 0.0f,
	.roll		= 0.0f,
	.position	= (vec4){{0.0f, 0.0f, 0.0f, 1.0f}}
};
user_input_t user_input = 0;

int main()
{
	GLFWwindow *window		   = 0;
	unsigned int shaderProgram = 0;
	int retVal                 = 0;

	if (!glfwInit()) {
		return 1;
	}
	window = init(width, height, "Musings");
	if (!window) {
		fprintf(stderr, "could not create window\n");

		retVal = 1;
		goto shutdown;
	}

	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	glfwSetFramebufferSizeCallback(window, onFrameBufferSizeChange);
	glfwSetCursorPosCallback(window, handleCursorMove);
	glfwSetKeyCallback(window, handleKeyInput);

	if (compileShaders("resources/shaders/vert.glsl",
						"resources/shaders/frag.glsl",
					   &shaderProgram) != 0) {
		retVal = 1;
		goto teardown;
	}
	glUseProgram(shaderProgram);
	int modelLoc      = glGetUniformLocation(shaderProgram, "model");
	int viewLoc		  = glGetUniformLocation(shaderProgram, "view");
	int projectionLoc = glGetUniformLocation(shaderProgram, "projection");
	int textureLoc    = glGetUniformLocation(shaderProgram, "tex");
	
	glUniform1i(textureLoc, 0);
	glActiveTexture(GL_TEXTURE0);
	
	mat4 proj = mat4Perspective(90.0f * PI / 180.0f, 16.0f / 9.0f, 1.0f, 1000.0f);
	glUniformMatrix4fv(projectionLoc, 1, GL_TRUE, (void *)&proj);

	model_t *models = 0;
	uint64_t nmodels = loadModels(&models);
	if (nmodels == -1) {
		fprintf(stderr, "ERROR: loadModels failed: %zd\n", nmodels);
		goto deallocate;
	}
	
	float start = glfwGetTime();
	while (!glfwWindowShouldClose(window)) {
		float time = glfwGetTime();
		processInput(window, time - start);
		start = time;
		
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		mat4 view = mat4ViewEuler(camera.position,
								  camera.pitch * PI / 180.0f,
								  camera.yaw  * PI / 180.0f,
								  camera.roll * PI / 180.0f);
		glUniformMatrix4fv(viewLoc, 1, GL_TRUE, (void *)&view);

		for (uint64_t i = 0; i < nmodels; ++i) {
			glBindTexture(GL_TEXTURE_2D, models[i].texture);
			glBindVertexArray(models[i].vao);
			glUniformMatrix4fv(modelLoc, 1, GL_TRUE, (void*)&models[i].model);			
			glDrawElements(GL_TRIANGLES, models[i].numElements, GL_UNSIGNED_INT, 0);
		}

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

deallocate:
	if (models != NULL) {
		freeModels(models);
	}
	glDeleteProgram(shaderProgram);
teardown:
	glfwDestroyWindow(window);
shutdown:
	glfwTerminate();

	return retVal;
}

GLFWwindow *init(int width, int height, const char *title)
{
	GLFWwindow *window = 0;
	
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	window = glfwCreateWindow(width, height, title, glfwGetPrimaryMonitor(), NULL);
	if (!window) {
		return 0;
	}

	glfwMakeContextCurrent(window);
	glViewport(0, 0, width, height);
	glEnable(GL_DEPTH_TEST);

	return window;
}

void onFrameBufferSizeChange(GLFWwindow *_window, int _width, int _height)
{
	width = _width;
	height = _height;
	glViewport(0, 0, width, height);
}

void processInput(GLFWwindow *window, float dt)
{
	vec4 originalFront = (vec4){{0.0f, 0.0f, -1.0f, 1.0f}};
	vec4 originalRight = (vec4){{1.0f, 0.0f, 0.0f, 1.0f}};
	vec4 cameraFront = vec4MulMat4(originalFront,
								   mat4RotateY(camera.yaw * PI / 180.0f));
	vec4 cameraRight = vec4MulMat4(originalRight,
								   mat4RotateY(camera.yaw * PI / 180.0f));

	float multiplier = 1.0f;
	if ((WALK_FRONT || WALK_BACK) && (STRAFE_RIGHT || STRAFE_LEFT)) {
		multiplier = ONE_OVER_ROOT_2;
	}
	if (user_input & WALK_FRONT) {
		camera.position = vec4AddVec4(camera.position,
									  vec4MulScalar(
													cameraFront,
												    CAMERA_SPEED * dt * multiplier));
	}
	if (user_input & WALK_BACK) {
		camera.position = vec4AddVec4(camera.position,
									  vec4MulScalar(cameraFront, -CAMERA_SPEED * dt * multiplier));
	}

	if (user_input & STRAFE_RIGHT) {
		camera.position = vec4AddVec4(camera.position,
									  vec4MulScalar(cameraRight, CAMERA_SPEED * dt * multiplier));		
	}
	if (user_input & STRAFE_LEFT) {
		camera.position = vec4AddVec4(camera.position,
									  vec4MulScalar(cameraRight, -CAMERA_SPEED * dt * multiplier));		
	}
}

uint64_t handle_input(uint64_t state, uint64_t input, int action)
{
	if (action == GLFW_PRESS) {
		state |= input;
	} else if (action == GLFW_RELEASE) {
		state &= (0xFFFFFFFF & ~input);
	}
	return state;
}

void handleKeyInput(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, true);
	}

	switch(key) {
	case GLFW_KEY_W:
		user_input = handle_input(user_input, WALK_FRONT, action);
		break;
	case GLFW_KEY_S:
		user_input = handle_input(user_input, WALK_BACK, action);		
		break;
	case GLFW_KEY_A:
		user_input = handle_input(user_input, STRAFE_LEFT, action);
		break;
	case GLFW_KEY_D:
		user_input = handle_input(user_input, STRAFE_RIGHT, action);		
		break;
	}
}

void handleCursorMove(GLFWwindow* window, double xpos, double ypos)
{
	camera.yaw  += -xpos * 0.01;
	camera.pitch += -ypos * 0.01;

	if (camera.pitch < -80.0f) {
		camera.pitch = -80.0f;
	} else if (camera.pitch > 80.0f) {
		camera.pitch = 80.0f;
	}
	glfwSetCursorPos(window, 0.0f, 0.0f);
}

int compileShaders(const char *vertFilepath, const char *fragFilepath,
				   unsigned int *shaderProg)
{
	unsigned int vertShader;
	unsigned int fragShader;
	int success;
	char infoLog[512];
	
	char *vertShaderSrc = util_read_file(vertFilepath);
	if (vertShaderSrc == NULL) {
		fprintf(stderr, "error: could not read shader file: %s\n", vertFilepath);
		return 1;
	}
	vertShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertShader, 1, (const char**)&vertShaderSrc, NULL);
	glCompileShader(vertShader);
	free(vertShaderSrc);
	glGetShaderiv(vertShader, GL_COMPILE_STATUS, &success);
	if (!success) {
		glGetShaderInfoLog(vertShader, 512, NULL, infoLog);
		fprintf(stderr, "error: vertex shader compilation failed: %s\n", infoLog);

		return 1;
	}

	char *fragShaderSrc = util_read_file(fragFilepath);
	if (fragShaderSrc == NULL) {
		fprintf(stderr, "error: could not read shader file: %s\n", fragFilepath);
		return 1;
	}
	fragShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragShader, 1, (const char**)&fragShaderSrc, NULL);
	glCompileShader(fragShader);
	free(fragShaderSrc);
	glGetShaderiv(fragShader, GL_COMPILE_STATUS, &success);
	if (!success) {
		glGetShaderInfoLog(fragShader, 512, NULL, infoLog);
		fprintf(stderr, "error: fragment shader compilation failed: %s\n", infoLog);

		return 1;
	}

	*shaderProg = glCreateProgram();
	glAttachShader(*shaderProg, vertShader);
	glAttachShader(*shaderProg, fragShader);

	glLinkProgram(*shaderProg);
	glGetProgramiv(*shaderProg, GL_LINK_STATUS, &success);
	if (!success) {
		glGetShaderInfoLog(*shaderProg, 512, NULL, infoLog);
		fprintf(stderr, "error: shader program linking failed: %s\n", infoLog);

		return 1;
	}

	glDeleteShader(vertShader);
	glDeleteShader(fragShader);

	return 0;
}
