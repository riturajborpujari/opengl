#version 330 core
precision mediump float;

out		vec4	  fragColor;
in  	vec3 	  vertColor;
in  	vec2 	  uv;
uniform sampler2D tex;

void main() {
	fragColor = mix(texture(tex, uv), vec4(vertColor, 1.0), 0.5);
}
