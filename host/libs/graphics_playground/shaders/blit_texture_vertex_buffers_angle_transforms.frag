#version 460

layout(constant_id = 1) const uint ANGLEDither = 0u;

layout(push_constant, std430) uniform ANGLEUniformBlock
{
    uvec2 acbBufferOffsets;
    vec2 depthRange;
    uint renderArea;
    uint flipXY;
    uint dither;
    uint misc;
} ANGLEUniforms;

layout(set = 1, binding = 0) uniform sampler2D uTexture;

layout(location = 0) flat in mediump vec4 iColor;
layout(location = 1) noperspective in vec2 iUV;

layout(location = 0) out vec4 oColor;

void main() {
    vec4 color = iColor;

    color = texture(uTexture, iUV);
    if (ANGLEDither != 0u) {
        color.r = 0.5;
    }

    oColor = color;
}