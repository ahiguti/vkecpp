#version 460

layout (location = 0) in vec3 vary_color;
layout (location = 1) in vec3 vary_normal;
layout (location = 2) in mat4 vary_view;
layout (location = 6) in mat4 vary_projection;
layout (location = 10) in vec4 vary_fore_color;
layout (location = 11) in vec4 vary_back_color;
layout (location = 12) in vec2 vary_coord;
layout (location = 13) in float vary_highlight;

layout (location = 0) out vec4 frag_color;

layout (set = 0, binding = 2) uniform sampler2D tex_sampler;

void main()
{
  vec4 dummy_color = vary_projection * vary_view * vary_back_color * 0.0001f;
    // vary_*変数未使用の警告が出ないようにするためのダミーの値
  // frag_color = vec4(vary_color, 1.0f) * 0.5 + vary_fore_color * 0.5
  //   + dummy_color;
  frag_color = texture(tex_sampler, vary_coord) + dummy_color
    + vec4(vary_highlight);
  // frag_color = vec4(vary_coord, 1.0, 1.0) + dummy_color;
}
