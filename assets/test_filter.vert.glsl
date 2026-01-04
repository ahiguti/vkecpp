#version 460

layout (location = 0) in vec2 vin_position;

layout (location = 0) out vec2 vary_coord;

void main()
{
  vary_coord = (vin_position + 1.0) * 0.5;
  gl_Position = vec4(vin_position, 1.0, 1.0);
}
