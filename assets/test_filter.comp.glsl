#version 460

layout (local_size_x = 16, local_size_y = 16) in;

layout (set = 0, binding = 0) uniform sampler2D src_image;
layout (set = 0, binding = 1, rgba8) uniform writeonly image2D dst_image;

void main()
{
  ivec2 pos = ivec2(gl_GlobalInvocationID.xy);
  ivec2 size = imageSize(dst_image);
  if (pos.x >= size.x || pos.y >= size.y) {
    return;
  }

  vec2 uv = (vec2(pos) + 0.5) / vec2(size);
  vec4 c = texture(src_image, uv);
  
  // Same logic as test_filter.frag.glsl:
  // frag_color = vec4(0.0, 0.0, 0.0, 0.0) + c * 1.0;
  
  imageStore(dst_image, pos, c);
}
