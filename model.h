#ifndef __MODEL_H__

#include "geometry.h"
#include "util.h"

typedef struct {
	unsigned int 	vao, vbo, ebo;
	mat4 		 	model;
	unsigned int 	texture;	
	uint64_t 	 	numElements;	
} model_t;

static int loadTexture(char *filepath, unsigned int *texture);
static uint64_t createCube(unsigned int *vao, unsigned int *vbo, unsigned int *ebo);
uint64_t loadModels(model_t **models);
void   freeModels(model_t *models);

#endif	// __MODEL_H__

#ifdef MODEL_IMPLEMENTATION

uint64_t loadModels(model_t **models)
{
	unsigned int vao, vbo, ebo;
	unsigned int texture = 0;

	model_t *data = malloc(20 * sizeof(model_t));
	if (data == NULL) {
		return -1;
	}

	stbi_set_flip_vertically_on_load(true);
	if (loadTexture("resources/textures/wall.jpg", &texture) != 0) {
		free(data);
		return -2;
	}

	uint64_t numElements = createCube(&vao, &vbo, &ebo);
		
	//data[0] = (model_t){
	//	.texture = texture,
	//	.vao 	 = vao,
	//	.vbo	 = vbo,
	//	.ebo	 = ebo,
	//	.numElements = numElements,
	//	.model = mat4MulMat4Many((mat4[]){
	//			mat4Translate(100.0f, 0.0f, -100.0f),
	//			mat4RotateY(90.0f * PI / 180.0f),
	//		}, 2)
	//};

	for (int i = 0; i < 10; ++i) {
  		data[i] = (model_t){
			.texture = texture,
			.vao 	 = vao,
			.vbo	 = vbo,
			.ebo	 = ebo,
			.numElements = numElements,
			.model = mat4MulMat4Many((mat4[]){ mat4Translate((float)i * -400.0f, 0.0f, -200.0f) }, 1)
		};

		data[i + 10] = (model_t){
			.texture = texture,
			.vao 	 = vao,
			.vbo	 = vbo,
			.ebo	 = ebo,
			.numElements = numElements,
			.model = mat4MulMat4Many((mat4[]){ mat4Translate((float)i * -400.0f, 0.0f, -800.0f) }, 1)
		};
	}
	
	*models = data;
	return 20;
}

void freeModels(model_t *models)
{
	free(models);
}

uint64_t createCube(unsigned int *vao, unsigned int *vbo, unsigned int *ebo)
{	
	float vertices[] = {
		// front face
		-200.0f,  	-100.0f,  -2.5f,	0.2, 0.2, 0.2,		0.0, 0.0,
		 200.0f,  	-100.0f,  -2.5f,	0.2, 0.2, 0.2,		4.0, 0.0,
		 200.0f,  	 100.0f,  -2.5f,	0.2, 0.2, 0.2,		4.0, 4.0,
		-200.0f,   	 100.0f,  -2.5f,	0.2, 0.2, 0.2,		0.0, 4.0,

		// back face
		-200.0f,  	-100.0f,   2.5f,	0.2, 0.2, 0.2,		4.0, 0.0,
		 200.0f,  	-100.0f,   2.5f,	0.2, 0.2, 0.2,		0.0, 0.0,
		 200.0f,	 100.0f,   2.5f,	0.2, 0.2, 0.2,		0.0, 4.0,
		-200.0f,	 100.0f,   2.5f,	0.2, 0.2, 0.2,		4.0, 4.0,
	};
	unsigned int indices[] = {
		// front
		0, 1, 2,
		0, 2, 3,

		// back
		4, 5, 6,
		4, 6, 7,

		// left
		0, 3, 4,
		4, 3, 7,

		// right
		1, 5, 6,
		1, 6, 2,

		// top
		3, 2, 6,
		3, 6, 7,

		// bottom
		4, 5, 1,
		4, 1, 0
	};
	glGenVertexArrays(1, vao);
	glGenBuffers(1, vbo);
	glGenBuffers(1, ebo);

	glBindVertexArray(*vao);
	glBindBuffer(GL_ARRAY_BUFFER, *vbo);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *ebo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	// vertex index should be `0` to match shader layout(location=0)
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_TRUE, 8 * sizeof(float), 0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 3, GL_FLOAT, GL_TRUE, 8 * sizeof(float),
						  (void *)(3 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(2, 2, GL_FLOAT, GL_TRUE, 8 * sizeof(float),
						  (void *)(6 * sizeof(float)));
	glEnableVertexAttribArray(2);

	// element array buffer can be unbound only after unbinding Vertex Array object
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindVertexArray(0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	return 36; // numElements
}

int loadTexture(char *filepath, unsigned int *texture)
{
	int imgWidth, imgHeight, imgNChannels;
	unsigned char *imgData = stbi_load(filepath, &imgWidth, &imgHeight,
									   &imgNChannels, 0);
	if (!imgData) {
		return 1;
	}
	
	glGenTextures(1, texture);
	glBindTexture(GL_TEXTURE_2D, *texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, imgWidth, imgHeight, 0, GL_RGB,
				 GL_UNSIGNED_BYTE, imgData);
	glGenerateMipmap(GL_TEXTURE_2D);
	stbi_image_free((void *)imgData);
	
	return 0;
}

#endif // MODEL_IMPLEMENTATION
