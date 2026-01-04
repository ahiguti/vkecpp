#version 460

layout (location = 0) in vec2 vary_coord;

layout (location = 0) out vec4 frag_color;

layout (set = 0, binding = 0) uniform sampler2D tex_sampler;

void main()
{
  vec4 c = texture(tex_sampler, vary_coord);
  // float v = (c.r + c.g + c.z) * 0.3333f;
  // frag_color = c.gbra;
  frag_color = vec4(0.0, 0.0, 0.0, 0.0) + c * 1.0;
}

