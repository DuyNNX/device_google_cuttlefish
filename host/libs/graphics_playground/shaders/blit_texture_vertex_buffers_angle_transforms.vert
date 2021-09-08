#version 460

layout(constant_id = 0) const bool ANGLESurfaceRotation = false;

layout(set = 0, binding = 0, std140) uniform defaultUniformsVS
{
    vec4 _usk_RTAdjust;
    mat3 _uumatrix_S1_c0;
} SkiaUniforms;

layout(push_constant, std430) uniform ANGLEUniformBlock {
    uvec2 acbBufferOffsets;
    vec2 depthRange;
    uint renderArea;
    uint flipXY;
    uint dither;
    uint misc;
} ANGLEUniforms;

layout(location = 0) in vec2 vPosition;
layout(location = 1) in vec4 vColor;
layout(location = 2) in vec2 vUV;

layout(location = 0) flat out mediump vec4 oColor;
layout(location = 1) noperspective out vec2 oUV;

vec4 _21;

vec4 ANGLETransformPosition(vec4 position)
{
    uint _39 = ANGLEUniforms.flipXY;
    mediump uint mp_copy_39 = _39;
    return vec4(mix(position.xy, position.yx, bvec2(ANGLESurfaceRotation)) * unpackSnorm4x8(mp_copy_39).zw, (((ANGLEUniforms.misc >> 20u) & 1u) != 0u) ? ((position.z + position.w) * 0.5) : position.z, position.w);
}

void main() {
    oColor = vColor;
    gl_Position = vec4(vPosition, 0.0, 1.0);
    gl_Position = vec4((gl_Position.xy * SkiaUniforms._usk_RTAdjust.xz) + (gl_Position.ww * SkiaUniforms._usk_RTAdjust.yw), 0.0, gl_Position.w);
    gl_Position = ANGLETransformPosition(gl_Position);
    oUV = vUV;
}
