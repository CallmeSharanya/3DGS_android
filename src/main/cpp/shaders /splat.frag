#version 300 es
precision mediump float;

// The color received from the vertex shader
in vec4 v_color;
out vec4 fragColor;

void main() {
    // Just output the final color
    fragColor = v_color;
}