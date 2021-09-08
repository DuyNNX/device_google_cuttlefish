#version 460

layout(constant_id = 1) const uint ANGLEDither = 0u;
const float ditherConstants[4] = float[](-0.01171875, 0.00390625, 0.01171875, -0.00390625);

layout(push_constant, std430) uniform ANGLEUniformBlock
{
    uvec2 acbBufferOffsets;
    vec2 depthRange;
    uint renderArea;
    uint flipXY;
    uint dither;
    uint misc;
} ANGLEUniforms;

layout(set = 1, binding = 0) uniform mediump sampler2D uTexture;

layout(location = 0) flat in mediump vec4 iColor;
layout(location = 1) noperspective in vec2 iUV;

layout(location = 0) out mediump vec4 oColor;

void main() {
    mediump vec3 ditherValues = vec3(0.0);

    mediump vec4 color = iColor;

    color = texture(uTexture, iUV);

    mediump vec4 colorExtraTemp = color;


    oColor = color;
}