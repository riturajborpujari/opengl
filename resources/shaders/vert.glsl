#version 330 core
precision mediump float;

layout (location=0) in vec3 pos;
layout (location=1) in vec3 col;
layout (location=2) in vec2 tex;

out		vec3 vertColor;
out 	vec2 uv;
uniform mat4 model;
uniform mat4 projection;
uniform mat4 view;

void main() {
	vertColor 	  = col;
	uv		      = tex;
	vec4 position = vec4(pos, 1.0);

	gl_Position	  = projection * view * model * position;
}
