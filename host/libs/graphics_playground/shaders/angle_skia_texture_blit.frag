#version 460

layout(constant_id = 1) const uint ANGLEDither = 0u;
const float _57[4] = float[](-0.01171875, 0.00390625, 0.01171875, -0.00390625);

layout(push_constant, std430) uniform ANGLEUniformBlock
{
    uvec2 acbBufferOffsets;
    vec2 depthRange;
    uint renderArea;
    uint flipXY;
    uint dither;
    uint misc;
} ANGLEUniforms;

layout(set = 1, binding = 0) uniform mediump sampler2D _uuTextureSampler_0_S0;

layout(location = 0) out mediump vec4 _usk_FragColor;
layout(location = 0) noperspective in vec2 _uvlocalCoord_S0;
mediump float s15f6;
uint s15f7;

void main()
{
    mediump vec4 _uoutputColor_S0 = vec4(1.0);
    mediump vec3 s15f8 = vec3(0.0);
    vec2 _utexCoord = _uvlocalCoord_S0;
    mediump vec4 _u_0_color = texture(_uuTextureSampler_0_S0, _utexCoord);
    mediump vec3 _41 = _u_0_color.xyz * _u_0_color.w;
    _u_0_color = vec4(_41.x, _41.y, _41.z, _u_0_color.w);
    _uoutputColor_S0 = _u_0_color;
    _usk_FragColor = _uoutputColor_S0;
    if (ANGLEDither != 0u)
    {
        s15f6 = _57[((uint(gl_FragCoord.x) & 1u) << 1u) | (uint(gl_FragCoord.y) & 1u)];
        s15f7 = (ANGLEDither >> 0u) & 3u;
        switch (s15f7)
        {
            case 1u:
            {
                s15f8 = vec3(s15f6 * 2.0);
                break;
            }
            case 2u:
            {
                s15f8 = vec3(s15f6);
                break;
            }
            case 3u:
            {
                s15f8 = vec3(s15f6, s15f6 * 0.5, s15f6);
                break;
            }
        }
        mediump vec3 _105 = _usk_FragColor.xyz + s15f8;
        _usk_FragColor = vec4(_105.x, _105.y, _105.z, _usk_FragColor.w);
    }
}
