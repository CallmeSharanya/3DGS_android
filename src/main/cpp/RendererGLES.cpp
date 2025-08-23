#include "RendererGLES.h"
#include <android/log.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <stdlib.h>
#include <cmath>

#define LOG_TAG "RendererGLES_Final"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

void checkGLError(const char* op) {
    for (GLint error = glGetError(); error; error = glGetError()) {
        LOGE("after %s() glError (0x%x)", op, error);
    }
}

// [SHADERS STAY THE SAME - keeping your existing shader code]
const char* VERTEX_SHADER_FINAL = R"glsl(
    #version 300 es
    precision highp float;

    uniform mat4 u_viewMatrix;
    uniform mat4 u_projMatrix;
    uniform vec2 u_focal;
    uniform vec2 u_viewport;

    layout(location = 0) in vec3 a_position;
    layout(location = 1) in vec3 a_color_dc;
    layout(location = 2) in float a_opacity_pre_sig;
    layout(location = 3) in vec3 a_scale_pre_exp;
    layout(location = 4) in vec4 a_rot;

    const vec2 quad_vertices[4] = vec2[](
        vec2(-1.0, -1.0),
        vec2(1.0, -1.0),
        vec2(-1.0, 1.0),
        vec2(1.0, 1.0)
    );

    out vec4 v_color;
    out vec2 v_uv;

    void main() {
        vec3 scale = exp(a_scale_pre_exp);
        float opacity = 1.0 / (1.0 + exp(-a_opacity_pre_sig));

        vec4 pos_view = u_viewMatrix * vec4(a_position, 1.0);

        if (pos_view.z > -0.2) {
            gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
            return;
        }

        vec4 q = normalize(a_rot);
        mat3 R = mat3(
            1.0 - 2.0 * (q.z * q.z + q.w * q.w), 2.0 * (q.y * q.z - q.x * q.w), 2.0 * (q.y * q.w + q.x * q.z),
            2.0 * (q.y * q.z + q.x * q.w), 1.0 - 2.0 * (q.y * q.y + q.w * q.w), 2.0 * (q.z * q.w - q.x * q.y),
            2.0 * (q.y * q.w - q.x * q.z), 2.0 * (q.z * q.w + q.x * q.y), 1.0 - 2.0 * (q.y * q.y + q.z * q.z)
        );

        mat3 S = mat3(
            scale.x, 0.0, 0.0,
            0.0, scale.y, 0.0,
            0.0, 0.0, scale.z
        );

        mat3 M = S * R;
        mat3 V = transpose(M) * M;

        mat3 J = mat3(
            u_focal.x / pos_view.z, 0.0, -(u_focal.x * pos_view.x) / (pos_view.z * pos_view.z),
            0.0, u_focal.y / pos_view.z, -(u_focal.y * pos_view.y) / (pos_view.z * pos_view.z),
            0.0, 0.0, 0.0
        );

        mat3 W = mat3(u_viewMatrix);
        mat3 T = W * J;
        mat3 cov2D = transpose(T) * transpose(V) * T;

        float det = cov2D[0][0] * cov2D[1][1] - cov2D[0][1] * cov2D[0][1];
        if (det == 0.0) {
            gl_Position = vec4(2.0, 2.0, 2.0, 1.0);
            return;
        }

        float trace = 0.5 * (cov2D[0][0] + cov2D[1][1]);
        float eigenvalue = trace + sqrt(max(0.01, trace * trace - det));
        float radius = ceil(3.0 * sqrt(eigenvalue));

        vec4 pos_clip = u_projMatrix * pos_view;

        vec2 quad_v = quad_vertices[gl_VertexID];
        gl_Position = pos_clip + vec4(quad_v * radius / u_viewport, 0.0, 0.0) * pos_clip.w;

        const float SH_C0 = 0.28209479;
        v_color = vec4(a_color_dc * SH_C0 + 0.5, opacity);
        v_uv = quad_v;
    }
)glsl";

const char* FRAGMENT_SHADER_FINAL = R"glsl(
    #version 300 es
    precision highp float;

    in vec4 v_color;
    in vec2 v_uv;
    out vec4 fragColor;

    void main() {
        float A = dot(v_uv, v_uv);
        if (A > 1.0) {
            discard;
        }
        float alpha = exp(-A) * v_color.a;

        if (alpha < 1.0 / 255.0) {
            discard;
        }

        fragColor = vec4(v_color.rgb, alpha);
    }
)glsl";

RendererGLES::RendererGLES() {}
RendererGLES::~RendererGLES() {
    if (m_program > 0) glDeleteProgram(m_program);
    if (m_vbo > 0) glDeleteBuffers(1, &m_vbo);
    if (m_vao > 0) glDeleteVertexArrays(1, &m_vao);
}

void RendererGLES::init() {
    m_program = createProgram(VERTEX_SHADER_FINAL, FRAGMENT_SHADER_FINAL);
    if (m_program == 0) {
        LOGE("Could not create final program.");
        return;
    }

    // FIXED: Get ALL uniform locations correctly
    m_viewMatrixLocation = glGetUniformLocation(m_program, "u_viewMatrix");
    m_projMatrixLocation = glGetUniformLocation(m_program, "u_projMatrix");
    m_focalLocation = glGetUniformLocation(m_program, "u_focal");
    m_viewportLocation = glGetUniformLocation(m_program, "u_viewport");

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);

    LOGI("Final Renderer initialized successfully.");
    LOGI("Uniform locations - view: %d, proj: %d, focal: %d, viewport: %d",
         m_viewMatrixLocation, m_projMatrixLocation, m_focalLocation, m_viewportLocation);
}

void RendererGLES::uploadGaussianData(const std::vector<GaussianData>& gaussians) {
    m_gaussianCount = gaussians.size();
    if (m_gaussianCount == 0) return;

    glBindVertexArray(m_vao);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, m_gaussianCount * sizeof(GaussianData), gaussians.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GaussianData), (void*)offsetof(GaussianData, x));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(GaussianData), (void*)offsetof(GaussianData, f_dc_0));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(GaussianData), (void*)offsetof(GaussianData, opacity));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(GaussianData), (void*)offsetof(GaussianData, scale_0));
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(GaussianData), (void*)offsetof(GaussianData, rot_0));

    glVertexAttribDivisor(0, 1);
    glVertexAttribDivisor(1, 1);
    glVertexAttribDivisor(2, 1);
    glVertexAttribDivisor(3, 1);
    glVertexAttribDivisor(4, 1);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    LOGI("Uploaded %d gaussians to GPU.", m_gaussianCount);

    // Debug: Log first gaussian
    if (m_gaussianCount > 0) {
        const GaussianData& g = gaussians[0];
        LOGI("First Gaussian - Pos: (%.2f, %.2f, %.2f), Color: (%.2f, %.2f, %.2f), Opacity: %.2f",
             g.x, g.y, g.z, g.f_dc_0, g.f_dc_1, g.f_dc_2, g.opacity);
    }
}

void RendererGLES::resize(int width, int height) {
    glViewport(0, 0, width, height);
    m_viewportWidth = width;
    m_viewportHeight = height;
}

void RendererGLES::draw(float* viewMatrix, float* projectionMatrix) {
    if (m_program == 0 || m_gaussianCount == 0) {
        return;
    }

    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(m_program);

    // Set matrices
    glUniformMatrix4fv(m_viewMatrixLocation, 1, GL_FALSE, viewMatrix);
    glUniformMatrix4fv(m_projMatrixLocation, 1, GL_FALSE, projectionMatrix);

    // FIXED: Proper focal length calculation
    float focal_x = projectionMatrix[0] * m_viewportWidth / 2.0f;
    float focal_y = projectionMatrix[5] * m_viewportHeight / 2.0f;

    glUniform2f(m_focalLocation, focal_x, focal_y);
    glUniform2f(m_viewportLocation, (float)m_viewportWidth, (float)m_viewportHeight);

    // Enable blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    glBindVertexArray(m_vao);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, m_gaussianCount);
    checkGLError("glDrawArraysInstanced");
    glBindVertexArray(0);
}

GLuint RendererGLES::loadShader(GLenum type, const char* shaderSrc) {
    GLuint shader = glCreateShader(type);
    if (shader == 0) return 0;
    glShaderSource(shader, 1, &shaderSrc, nullptr);
    glCompileShader(shader);
    GLint compiled;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        GLint infoLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen > 1) {
            char* infoLog = (char*)malloc(infoLen);
            glGetShaderInfoLog(shader, infoLen, nullptr, infoLog);
            LOGE("Error compiling shader:\n%s", infoLog);
            free(infoLog);
        }
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint RendererGLES::createProgram(const char* vertexSrc, const char* fragmentSrc) {
    GLuint vertexShader = loadShader(GL_VERTEX_SHADER, vertexSrc);
    if (vertexShader == 0) return 0;
    GLuint fragmentShader = loadShader(GL_FRAGMENT_SHADER, fragmentSrc);
    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return 0;
    }
    GLuint program = glCreateProgram();
    if (program == 0) return 0;
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    GLint linked;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (!linked) {
        GLint infoLen = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infoLen);
        if (infoLen > 1) {
            char* infoLog = (char*)malloc(sizeof(char) * infoLen);
            glGetProgramInfoLog(program, infoLen, nullptr, infoLog);
            LOGE("Error linking program:\n%s", infoLog);
            free(infoLog);
        }
        glDeleteProgram(program);
        return 0;
    }
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    return program;
}