#version 460

#include "quaternion.inc.glsl"

layout (location = 0) in vec3 vin_position;
layout (location = 1) in vec3 vin_normal;
layout (location = 2) in vec3 vin_color;
layout (location = 3) in vec2 vin_coord;

layout (location = 4) in vec4 inst_translation_scale;
layout (location = 5) in vec4 inst_rotation;
layout (location = 6) in vec4 inst_translation_dt;
layout (location = 7) in vec4 inst_rotation_dt;

layout (location = 0) out vec3 vary_color;
layout (location = 1) out vec3 vary_normal;
layout (location = 2) out mat4 vary_view;
layout (location = 6) out mat4 vary_projection;
layout (location = 10) out vec4 vary_fore_color;
layout (location = 11) out vec4 vary_back_color;
layout (location = 12) out vec2 vary_coord;
layout (location = 13) out float vary_highlight;

layout (push_constant) uniform unif_viewproj_s {
  // push constantでview projectionを受け取る。
  mat4 viewproj;
} unif_viewproj;

layout (set = 0, binding = 0) uniform unif_camera_s {
  // uniformでviewとprojection等を受け取る。
  // テストのための無駄なデータも含んでいる。
  mat4 view;
  mat4 projection;
  vec4 framecnt;
  ivec4 num_instances_3;
} unif_camera;

layout (set = 0, binding = 1) uniform unif_scene_s {
  // テストのための無駄なデータも含んでいる。
  vec4 fore_color;
  vec4 back_color;
} unif_scene;

void main()
{
  vec3 pos_global =
    quat_rotate(inst_rotation, vin_position * inst_translation_scale.w)
    + inst_translation_scale.xyz;
  gl_Position = unif_viewproj.viewproj * vec4(pos_global, 1.0);
  vary_normal = vin_normal;
  vary_color = vin_color;
  vary_view = unif_camera.view;
  vary_projection = unif_camera.projection;
  vary_fore_color = unif_scene.fore_color;
  vary_back_color = unif_scene.back_color;
  vary_coord = vin_coord;
  vary_highlight = 0.0;
}
