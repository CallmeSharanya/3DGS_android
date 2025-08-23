// In RendererGLES.h
#ifndef RENDERERGLES_H
#define RENDERERGLES_H

#include "PlyLoader.h"
#include <vector>
#include <GLES3/gl3.h>

class RendererGLES {
public:
    RendererGLES();
    ~RendererGLES();

    void init();
    void resize(int width, int height);
    void draw(float* viewMatrix, float* projectionMatrix);
    void uploadGaussianData(const std::vector<GaussianData>& gaussians);

private:
    GLuint m_program = 0;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLint m_viewMatrixLocation = -1;
    GLint m_projMatrixLocation = -1;
    GLint m_focalLocation = -1;
    GLint m_viewportLocation = -1;
    int m_gaussianCount = 0;
    int m_viewportWidth = 0;
    int m_viewportHeight = 0;

    GLuint loadShader(GLenum type, const char* shaderSrc);
    GLuint createProgram(const char* vertexSrc, const char* fragmentSrc);
};

#endif //RENDERERGLES_H
