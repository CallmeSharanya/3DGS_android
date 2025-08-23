#include <jni.h>
#include <string>
#include <vector>
#include <memory> // Required for std::unique_ptr
#include <android/log.h>

#include "PlyLoader.h"
#include "RendererGLES.h"

// Define a logging tag for our app for easy filtering in Logcat
#define LOG_TAG "GaussianSplatting"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

// A smart pointer to manage the lifecycle of our C++ renderer object.
// This ensures it's automatically cleaned up when the app closes.
static std::unique_ptr<RendererGLES> g_renderer;

// JNI function corresponding to GaussianRenderer.nativeInit()
extern "C" JNIEXPORT void JNICALL
Java_com_research_gaussiansplatting_GaussianRenderer_nativeInit(
        JNIEnv* env,
        jobject /* this */) {
    LOGI("Native: nativeInit() called.");
    if (!g_renderer) {
        g_renderer = std::make_unique<RendererGLES>();
    }
    // Initialize the OpenGL ES state, shaders, etc.
    g_renderer->init();
}

// JNI function corresponding to GaussianRenderer.nativeResize()
extern "C" JNIEXPORT void JNICALL
Java_com_research_gaussiansplatting_GaussianRenderer_nativeResize(
        JNIEnv* env,
        jobject /* this */,
        jint width,
        jint height) {
    LOGI("Native: nativeResize() called with width %d, height %d.", width, height);
    if (g_renderer) {
        // Forward the new dimensions to our renderer
        g_renderer->resize(width, height);
    }
}

// JNI function corresponding to GaussianRenderer.nativeRender()
extern "C" JNIEXPORT void JNICALL
Java_com_research_gaussiansplatting_GaussianRenderer_nativeRender(
        JNIEnv* env,
        jobject /* this */,
        jfloatArray viewMatrix,
        jfloatArray projectionMatrix) {

    // This is the main render loop, called every frame.
    if (g_renderer) {
        // Get direct access to the float arrays from Kotlin/Java
        jfloat* view = env->GetFloatArrayElements(viewMatrix, nullptr);
        jfloat* proj = env->GetFloatArrayElements(projectionMatrix, nullptr);

        // Call the C++ draw function
        g_renderer->draw(view, proj);

        // Release the arrays to prevent memory leaks
        env->ReleaseFloatArrayElements(viewMatrix, view, 0);
        env->ReleaseFloatArrayElements(projectionMatrix, proj, 0);
    }
}

// JNI function corresponding to GaussianRenderer.nativeLoadPLY()
extern "C" JNIEXPORT jint JNICALL
Java_com_research_gaussiansplatting_GaussianRenderer_nativeLoadPLY(
        JNIEnv* env,
        jobject /* this */,
        jstring path) {

    // Get the file path from a Java String to a C++ string
    const char *nativePath = env->GetStringUTFChars(path, 0);
    LOGI("Native: nativeLoadPLY() called with path: %s", nativePath);

    // Use our PlyLoader to read the file into a temporary vector on the CPU
    std::vector<GaussianData> gaussians = PlyLoader::loadPly(nativePath);

    // Release the path string
    env->ReleaseStringUTFChars(path, nativePath);

    // If the renderer exists and data was loaded, upload it to the GPU
    if (g_renderer && !gaussians.empty()) {
        g_renderer->uploadGaussianData(gaussians);
    }

    // Return the number of loaded Gaussians back to the Kotlin UI
    return gaussians.size();
}

// JNI function corresponding to GaussianRenderer.nativeCleanup()
extern "C" JNIEXPORT void JNICALL
Java_com_research_gaussiansplatting_GaussianRenderer_nativeCleanup(
        JNIEnv* env,
        jobject /* this */) {
    LOGI("Native: nativeCleanup() called.");
    // Resetting the unique_ptr will call the RendererGLES destructor
    // and clean up all C++ and OpenGL resources.
    g_renderer.reset();
}
