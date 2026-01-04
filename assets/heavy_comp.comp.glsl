#version 460

layout (local_size_x = 8, local_size_y = 8) in;
layout (set = 0, binding = 0) uniform sampler2D src_image;
layout (set = 0, binding = 1, rgba8) uniform writeonly image2D dst_image;

layout(push_constant) uniform PushConstants {
  int iter_max;
} pc;

void main() {
  ivec2 image_sz = imageSize(dst_image);
  uvec2 coord = gl_GlobalInvocationID.xy;
  if (coord.x >= image_sz.x || coord.y >= image_sz.y) {
    return;
  }
  ivec2 sz = image_sz; // min(image_sz, ivec2(512, 512));
  int iter_max = pc.iter_max;
  if (coord.x >= sz.x || coord.y >= sz.y) {
    iter_max = 0;
  }
  vec2 c = (vec2(coord) / vec2(sz - 1)) * 2.0 - 1.0; // [-1, +1]
  uint i = 0;
  float x = 0.0;
  float y = 0.0;
  for (; i < iter_max; ++i) {
    float cxx = x * x + c.x;
    float x2 = x * 2.0;
    x = cxx - y * y;
    y = x2 * y + c.y;
  }
  vec2 uv = (vec2(coord) + 0.5) / vec2(image_sz);
  vec4 col = texture(src_image, uv);
  col.g = col.g + ((x * x + y * y < 4.0) ? 0.0 : 0.5);
  imageStore(dst_image, ivec2(coord), col);
}

