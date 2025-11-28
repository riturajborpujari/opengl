#ifndef __GEOMETRY_H__
#define __GEOMETRY_H__

#define PI					3.141592653589793
#define ONE_OVER_ROOT_2 	0.7071067811865475

typedef struct {
	float elements[4][4];
} mat4;

typedef struct {
	float elements[4];
} vec4;

mat4 mat4Identity();
mat4 mat4Translate(float x, float y, float z);
mat4 mat4Scale(float x, float y, float z);
mat4 mat4RotateX(float angle);
mat4 mat4RotateY(float angle);
mat4 mat4RotateZ(float angle);
mat4 mat4MulMat4(mat4 a, mat4 b);
mat4 mat4MulMat4Many(mat4 *matrices, size_t nmatrices);
mat4 mat4Perspective(float fovy, float aratio, float near, float far);
mat4 mat4ViewEuler(vec4 position, float alpha, float beta, float gamma);
vec4 vec4MulMat4(vec4 a, mat4 m);
vec4 vec4AddVec4(vec4 a, vec4 b);
vec4 vec4MulScalar(vec4 a, float m);

#endif	// __GEOMETRY_H__

#ifdef GEOMETRY_IMPLEMENTATION

mat4 mat4Identity() {
	return (mat4) {
		.elements = {
			{ 1.0f, 0.0f, 0.0f, 0.0f },
			{ 0.0f, 1.0f, 0.0f, 0.0f },
			{ 0.0f, 0.0f, 1.0f, 0.0f },
			{ 0.0f, 0.0f, 0.0f, 1.0f },
		}
	};
}

mat4 mat4Translate(float x, float y, float z)
{
	return (mat4) {
		.elements = {
			{1.0f, 0.0f, 0.0f, x},
			{0.0f, 1.0f, 0.0f, y},
			{0.0f, 0.0f, 1.0f, z},
			{0.0f, 0.0f, 0.0f, 1.0f},
		}
	};
}

mat4 mat4Scale(float x, float y, float z)
{
	return (mat4) {
		.elements = {
			{    x, 0.0f, 0.0f, 0.0f },
			{ 0.0f,    y, 0.0f, 0.0f },
			{ 0.0f, 0.0f,    z, 0.0f },
			{ 0.0f, 0.0f, 0.0f, 1.0f }
		}
	};
}

mat4 mat4RotateX(float angle)
{
	float sa = sinf(angle);
	float ca = cosf(angle);
	return (mat4){
		.elements = {
			{ 1.0f,	0.0f, 0.0f, 0.0f },
			{ 0.0f,   ca,  -sa, 0.0f },
			{ 0.0f,   sa,   ca, 0.0f },
			{ 0.0f,	0.0f, 0.0f, 1.0f },
		}
	};
}

mat4 mat4RotateY(float angle)
{
	float sa = sinf(angle);
	float ca = cosf(angle);
	return (mat4){
		.elements = {
			{   ca,	0.0f,   sa, 0.0f },
			{ 0.0f, 1.0f, 0.0f, 0.0f },
			{  -sa, 0.0f,   ca, 0.0f },
			{ 0.0f,	0.0f, 0.0f, 1.0f },
		}
	};
}

mat4 mat4RotateZ(float angle)
{
	float sa = sinf(angle);
	float ca = cosf(angle);
	return (mat4){
		.elements = {
			{   ca,	 -sa, 0.0f, 0.0f },
			{   sa,   ca, 0.0f, 0.0f },
			{ 0.0f, 0.0f, 1.0f, 0.0f },
			{ 0.0f,	0.0f, 0.0f, 1.0f },
		}
	};
}

mat4 mat4MulMat4(mat4 a, mat4 b)
{
	mat4 result = {0};
	for (int i = 0; i < 4; ++i) {
		for (int j = 0; j < 4; ++j) {
			result.elements[i][j] = a.elements[i][0] * b.elements[0][j] +
									a.elements[i][1] * b.elements[1][j] +
									a.elements[i][2] * b.elements[2][j] +
									a.elements[i][3] * b.elements[3][j];
		}
	}
	return result;
}

mat4 mat4MulMat4Many(mat4 *matrices, size_t nmatrices)
{
	mat4 result = mat4Identity();

	for (size_t i = 0; i < nmatrices; ++i) {
		result = mat4MulMat4(result, matrices[i]);
	}

	return result;
}

// Ref: https://www.songho.ca/opengl/gl_projectionmatrix.html
mat4 mat4Perspective(float fovy, float aratio, float near, float far)
{
	mat4 perspective = {0};
	float tangent    = tanf(fovy / 2.0f);
	float top        = near * tangent;
	float right      = top * aratio;

	perspective.elements[0][0] = near / right;
	perspective.elements[1][1] = near / top;
	perspective.elements[2][2] = -(far + near) / (far - near);
	perspective.elements[2][3] = -1;
	perspective.elements[3][2] = -(2 * far * near) / (far - near);
	perspective.elements[3][3] = 0;

	return perspective;
}

// constructs view matrix using euler angles and camera position
mat4 mat4ViewEuler(vec4 position, float alpha, float beta, float gamma)
{
	mat4 view = mat4Identity();
	mat4 translateToOrigin = mat4Translate(-position.elements[0],
										   -position.elements[1],
										   -position.elements[2]);

	mat4 rotateX = mat4RotateX(-alpha);
	mat4 rotateY = mat4RotateY(-beta);
	mat4 rotateZ = mat4RotateZ(-gamma);

	view = mat4MulMat4(view, rotateX);
	view = mat4MulMat4(view, rotateY);
  	view = mat4MulMat4(view, rotateZ);
	view = mat4MulMat4(view, translateToOrigin);
	
	return view;
}

vec4 vec4MulMat4(vec4 a, mat4 m)
{
	vec4 result = {0};
	for (int i = 0; i < 4; ++i) {
		result.elements[i] =
			m.elements[i][0] * a.elements[0] +
			m.elements[i][1] * a.elements[1] +
			m.elements[i][2] * a.elements[2] +
			m.elements[i][3] * a.elements[3];
	}
	return result;
}

vec4 vec4AddVec4(vec4 a, vec4 b)
{
	return (vec4){
		{
			a.elements[0] + b.elements[0],
			a.elements[1] + b.elements[1],
			a.elements[2] + b.elements[2],
			a.elements[3] + b.elements[3],
		}
	};
}

vec4 vec4MulScalar(vec4 a, float m)
{
	return (vec4) {
		{
			a.elements[0] * m,
			a.elements[1] * m,
			a.elements[2] * m,
		}
	};
}

#endif  // GEOMETRY_IMPLEMENTATION

