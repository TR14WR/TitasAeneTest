#ifndef TITASAENE_RENDERERSHADERS_H
#define TITASAENE_RENDERERSHADERS_H

// =============================================================================
// RendererShaders — исходники GLSL и константы ортографической проекции.
// Подключается только из модулей, которые создают контекст OpenGL.
// =============================================================================

// Высота видимой области по Y: от -2 до +2 (итого 4 единицы).
inline constexpr float kProjectionHalfHeight = 2.f;
inline constexpr float kProjectionNearPlane = -1.f;
inline constexpr float kProjectionFarPlane = 1.f;

inline const char* kVertexShaderGlsl = R"vertex(#version 300 es
in vec3 inPosition;
in vec2 inUV;

out vec2 fragUV;

uniform mat4 uProjection;

void main() {
    fragUV = inUV;
    gl_Position = uProjection * vec4(inPosition, 1.0);
}
)vertex";

inline const char* kFragmentShaderGlsl = R"fragment(#version 300 es
precision mediump float;

in vec2 fragUV;

uniform sampler2D uTexture;
uniform vec4 uTint;

out vec4 outColor;

void main() {
    outColor = uTint + texture(uTexture, fragUV) * 0.1;
}
)fragment";

#endif
