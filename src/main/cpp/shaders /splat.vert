#version 300 es
precision mediump float;

uniform mat4 u_mvpMatrix;

// These are the attributes for each Gaussian, coming from the VBO
layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_color;
layout(location = 2) in float a_opacity;

// We pass the color to the fragment shader
out vec4 v_color;

// From sh_utils.py: C0 = 0.28209479177387814
const float SH_C0 = 0.28209479;

void main() {
    gl_Position = u_mvpMatrix * vec4(a_position, 1.0);

    // For now, render a fixed size point for each Gaussian
    gl_PointSize = 2.0;

    // The f_dc values are not quite RGB. We convert them using the SH2RGB formula.
    vec3 color = a_color * SH_C0 + 0.5;
    v_color = vec4(clamp(color, 0.0, 1.0), a_opacity);
}