#version 420 core

// two triangles to form a quad
layout(location = 0) in vec2 position;

out vec2 vs_position;

void main(void)
{
	vs_position = (1.0f+position.xy)/2.0f;
	gl_Position = vec4(position.x, position.y, 0.0f, 1.0f);
}