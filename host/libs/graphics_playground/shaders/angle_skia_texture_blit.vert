#version 460

layout(constant_id = 0) const bool ANGLESurfaceRotation = false;

layout(set = 0, binding = 0, std140) uniform defaultUniformsVS
{
    vec4 _usk_RTAdjust;
} _14;

layout(push_constant, std430) uniform ANGLEUniformBlock
{
    uvec2 acbBufferOffsets;
    vec2 depthRange;
    uint renderArea;
    uint flipXY;
    uint dither;
    uint misc;
} ANGLEUniforms;

layout(location = 0) in vec2 _uposition;
layout(location = 1) in vec2 _ulocalCoord;
layout(location = 0) noperspective out vec2 _uvlocalCoord_S0;
vec4 _21;

vec4 ANGLETransformPosition(vec4 position)
{
    uint _39 = ANGLEUniforms.flipXY;
    mediump uint mp_copy_39 = _39;
    return vec4(mix(position.xy, position.yx, bvec2(ANGLESurfaceRotation)) * unpackSnorm4x8(mp_copy_39).zw, (((ANGLEUniforms.misc >> 20u) & 1u) != 0u) ? ((position.z + position.w) * 0.5) : position.z, position.w);
}

void main()
{
    _uvlocalCoord_S0 = _ulocalCoord;
    gl_Position = vec4(_uposition, 0.0, 1.0);
    gl_Position = vec4((gl_Position.xy * _14._usk_RTAdjust.xz) + (gl_Position.ww * _14._usk_RTAdjust.yw), 0.0, gl_Position.w);
    gl_Position = ANGLETransformPosition(gl_Position);
}
