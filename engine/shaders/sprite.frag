#version 450

layout(set = 0, binding = 0) uniform sampler2D sprite_texture;
layout(push_constant) uniform Transform {
  vec2 center;
  vec2 size;
  vec2 canvas;
  float angle;
  float opacity;
} sprite;

layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 color;

void main() {
  vec4 texel = texture(sprite_texture, uv);
  color = vec4(texel.rgb, texel.a * sprite.opacity);
}
