#version 450
layout (location = 0) out vec3 vary_color;

void main()
{
  vec3 pos[3] = vec3[3](
    vec3( 1.0f,  1.0f,  0.0f),
    vec3(-1.0f,  1.0f,  0.0f),
    vec3( 1.0f, -1.0f,  0.0f)
  );
  vec3 col[3] = vec3[3](
    vec3(1.0f, 0.0f, 0.0f),
    vec3(0.0f, 1.0f, 0.0f),
    vec3(0.0f, 0.0f, 1.0f)
  );
  gl_Position = vec4(pos[gl_VertexIndex], 1.0f);
  vary_color = col[gl_VertexIndex];
}

// glslc -fshader-stage=vert -O test_tri.vert.glsl -o test_tri.vert.spv
