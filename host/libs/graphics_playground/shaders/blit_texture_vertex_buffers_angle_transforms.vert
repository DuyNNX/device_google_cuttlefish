#version 460

layout(constant_id = 0) const bool ANGLESurfaceRotation = false;

layout(set = 0, binding = 0, std140) uniform defaultUniformsVS
{
    vec4 _usk_RTAdjust;
    mat3 _uumatrix_S1_c0;
} _20;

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
layout(location = 1) in mediump vec4 _ucolor;
layout(location = 2) in vec2 _ulocalCoord;
layout(location = 0) flat out mediump vec4 _uvcolor_S0;
layout(location = 1) noperspective out vec2 _uvTransformedCoords_3_S0;
vec4 _26;

vec4 ANGLETransformPosition(vec4 position)
{
    uint _42 = ANGLEUniforms.flipXY;
    mediump uint mp_copy_42 = _42;
    return vec4(mix(position.xy, position.yx, bvec2(ANGLESurfaceRotation)) * unpackSnorm4x8(mp_copy_42).zw, (((ANGLEUniforms.misc >> 20u) & 1u) != 0u) ? ((position.z + position.w) * 0.5) : position.z, position.w);
}

void main()
{
    _uvcolor_S0 = _ucolor;
    gl_Position = vec4(_uposition, 0.0, 1.0);
    _uvTransformedCoords_3_S0 = mat3x2(_20._uumatrix_S1_c0[0].xy, _20._uumatrix_S1_c0[1].xy, _20._uumatrix_S1_c0[2].xy) * vec3(_ulocalCoord, 1.0);
    gl_Position = vec4((gl_Position.xy * _20._usk_RTAdjust.xz) + (gl_Position.ww * _20._usk_RTAdjust.yw), 0.0, gl_Position.w);
    gl_Position = ANGLETransformPosition(gl_Position);
}

