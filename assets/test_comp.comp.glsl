#version 460

#include "quaternion.inc.glsl"

layout (local_size_x = 32) in;

struct instance_data_s {
  vec4 translation_scale;
  vec4 rotation;
  vec4 translation_dt;
  vec4 rotation_dt;
};

layout (push_constant) uniform unif_instance_count_s {
  uint instance_count;
  float scale;
} unif_instance_count;

layout (binding = 0) buffer buf_instance_data_s {
  instance_data_s instance_data[];
} buf_instance_data;

void instance_data_update(inout instance_data_s inst)
{
  inst.rotation = normalize(
    quat_multiply(inst.rotation, inst.rotation_dt));
  inst.translation_scale.xyz =
    inst.translation_scale.xyz + inst.translation_dt.xyz;
  inst.translation_scale.w = unif_instance_count.scale;
  if (inst.translation_scale.x < -1.0 || inst.translation_scale.x > 1.0) {
    inst.translation_dt.x = -inst.translation_dt.x;
  }
  if (inst.translation_scale.y < -1.0 || inst.translation_scale.y > 1.0) {
    inst.translation_dt.y = -inst.translation_dt.y;
  }
  if (inst.translation_scale.z < -1.0 || inst.translation_scale.z > 1.0) {
    inst.translation_dt.z = -inst.translation_dt.z;
  }
}

void main()
{
  uint idx = gl_GlobalInvocationID.x;
  /*
  if (idx >= unif_instance_count.instance_count) {
    return;
  }
  */
  if (idx >= buf_instance_data.instance_data.length()) {
    return;
  }
  instance_data_update(buf_instance_data.instance_data[idx]);
}
