#version 460

layout(location = 0) in vec2 vPosition;
layout(location = 1) in vec4 vColor;
layout(location = 2) in vec2 vUV;

layout (location = 0) noperspective out vec2 oUV;

void main() {
    gl_Position = vec4(vPosition, 0.0, 1.0);
    oUV = vUV;
}
