#version 450
layout (location = 0) in vec3 vary_color;
layout (location = 0) out vec4 frag_color;

void main()
{
  frag_color = vec4(vary_color, 1.0f);
}

// glslc -fshader-stage=vert -O test_tri.vert.glsl -o test_tri.vert.spv

