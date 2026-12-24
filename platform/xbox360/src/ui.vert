#version 450
// Interface 2D: posicao em pixels da tela, cor por vertice e coordenada do atlas.
layout(location = 0) in vec2 a_position;
layout(location = 1) in vec4 a_color;
layout(location = 2) in vec2 a_uv;
layout(location = 0) out vec4 v_color;
layout(location = 1) out vec2 v_uv;
layout(push_constant) uniform Push { vec4 scale; } pc;   // x: 2/largura  y: 2/altura

void main()
{
	gl_Position = vec4(a_position.x * pc.scale.x - 1.0, 1.0 - a_position.y * pc.scale.y, 0.0, 1.0);
	v_color = a_color;
	v_uv = a_uv;
}
