#version 450

layout(push_constant) uniform Transform {
  vec2 center;
  vec2 size;
  vec2 canvas;
  float angle;
  float opacity;
  vec2 vertices[3];
  uint solid;
  layout(offset = 64) vec4 tint;
} sprite;

layout(location = 0) out vec2 uv;

const vec2 corners[] = vec2[](
  vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(1, 1)
);

void main() {
  uv = corners[gl_VertexIndex];
  if (sprite.solid != 0) {
    gl_Position = vec4(2.0 * sprite.vertices[gl_VertexIndex] / sprite.canvas - 1.0, 0.0, 1.0);
    return;
  }
  vec2 offset = (uv - 0.5) * sprite.size;
  float cosine = cos(sprite.angle);
  float sine = sin(sprite.angle);
  vec2 rotated = mat2(cosine, sine, -sine, cosine) * offset;
  gl_Position = vec4(2.0 * (sprite.center + rotated) / sprite.canvas - 1.0, 0.0, 1.0);
}
