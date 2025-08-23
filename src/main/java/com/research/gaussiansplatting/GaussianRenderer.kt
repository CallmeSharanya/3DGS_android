package com.research.gaussiansplatting

import android.opengl.GLES30
import android.opengl.GLSurfaceView
import android.opengl.Matrix
import javax.microedition.khronos.egl.EGLConfig
import javax.microedition.khronos.opengles.GL10

class GaussianRenderer : GLSurfaceView.Renderer {

    private var fpsCallback: ((Float) -> Unit)? = null
    private var lastTime = System.nanoTime()
    private var frameCount = 0

    // Camera matrices
    private val viewMatrix = FloatArray(16)
    private val projectionMatrix = FloatArray(16)

    // NEW: Model-specific properties derived from your Logcat output
    // These values tell the camera where to look.
    private val modelCenter = floatArrayOf(-3.25f, -5.25f, -23.63f)
    private val modelSize = 157.22f

    // Camera interaction parameters. These are controlled by CameraController.
    var cameraDistance = 1.0f // This will be reset, acts as a zoom multiplier
    var cameraRotationX = 15.0f // Start with a slight downward angle
    var cameraRotationY = 0.0f

    // JNI function declarations
    external fun nativeInit()
    external fun nativeResize(width: Int, height: Int)
    external fun nativeRender(viewMatrix: FloatArray, projectionMatrix: FloatArray)
    external fun nativeLoadPLY(path: String): Int
    external fun nativeCleanup()

    override fun onSurfaceCreated(gl: GL10?, config: EGLConfig?) {
        nativeInit()

        // Set clear color to a dark grey
        GLES30.glClearColor(0.1f, 0.1f, 0.1f, 1.0f)

        // Disable depth testing. For our splatting method with blending,
        // we rely on the GPU to blend sorted points, not discard them.
        GLES30.glDisable(GLES30.GL_DEPTH_TEST)

        // Enable blending
        GLES30.glEnable(GLES30.GL_BLEND)
        // This blending function is crucial for correct alpha compositing.
        GLES30.glBlendFunc(GLES30.GL_SRC_ALPHA, GLES30.GL_ONE_MINUS_SRC_ALPHA)
    }

    override fun onSurfaceChanged(gl: GL10?, width: Int, height: Int) {
        GLES30.glViewport(0, 0, width, height)

        val ratio = width.toFloat() / height.toFloat()
        // The near plane must be very close to see the model, and the far plane must be far enough to contain it.
        Matrix.frustumM(projectionMatrix, 0, -ratio, ratio, -1f, 1f, 0.1f, 1000f)

        nativeResize(width, height)
    }

    override fun onDrawFrame(gl: GL10?) {
        calculateFPS()

        // Clear the color and depth buffers
        GLES30.glClear(GLES30.GL_COLOR_BUFFER_BIT or GLES30.GL_DEPTH_BUFFER_BIT)

        // Update the view matrix based on user interaction
        updateViewMatrix()

        // Render the scene via our native C++ code
        nativeRender(viewMatrix, projectionMatrix)
    }

    // NEW: This function resets the camera to perfectly frame the model
    private fun resetCamera() {
        // Set a good starting rotation
        cameraRotationX = 15.0f
        cameraRotationY = 0.0f
        // Set the zoom distance based on the model's largest dimension
        cameraDistance = modelSize * 1.5f // Start a bit zoomed out
    }

    fun loadPLYModel(path: String): Int {
        val count = nativeLoadPLY(path)
        if (count > 0) {
            // NEW: If the model loads successfully, reset the camera to frame it.
            resetCamera()
        }
        return count
    }

    // NEW: The logic here is completely updated to use the model's center and size.
    private fun updateViewMatrix() {
        // Extract model center for clarity
        val targetX = modelCenter[0]
        val targetY = modelCenter[1]
        val targetZ = modelCenter[2]

        // Calculate the camera's position (the "eye") in 3D space.
        // It orbits around the model's center point based on user rotation input.
        val eyeX = targetX + cameraDistance * Math.sin(Math.toRadians(cameraRotationY.toDouble())) * Math.cos(Math.toRadians(cameraRotationX.toDouble()))
        val eyeY = targetY + cameraDistance * Math.sin(Math.toRadians(cameraRotationX.toDouble()))
        val eyeZ = targetZ + cameraDistance * Math.cos(Math.toRadians(cameraRotationY.toDouble())) * Math.cos(Math.toRadians(cameraRotationX.toDouble()))

        // Use the calculated eye and target positions to create the final view matrix.
        Matrix.setLookAtM(
            viewMatrix, 0,
            eyeX.toFloat(), eyeY.toFloat(), eyeZ.toFloat(), // Eye position
            targetX, targetY, targetZ,                      // Look at target (center of the model)
            0f, 1f, 0f                                     // Up vector (Y is up)
        )
    }

    fun setFpsCallback(callback: (Float) -> Unit) {
        fpsCallback = callback
    }

    private fun calculateFPS() {
        frameCount++
        val currentTime = System.nanoTime()
        val elapsedTime = (currentTime - lastTime) / 1_000_000_000.0

        if (elapsedTime >= 1.0) {
            val fps = frameCount / elapsedTime
            fpsCallback?.invoke(fps.toFloat())
            frameCount = 0
            lastTime = currentTime
        }
    }

    fun cleanup() {
        nativeCleanup()
    }
}