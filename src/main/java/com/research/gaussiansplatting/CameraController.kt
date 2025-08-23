package com.research.gaussiansplatting

import android.view.MotionEvent
import android.view.View
import kotlin.math.sqrt

class CameraController(private val renderer: GaussianRenderer) : View.OnTouchListener {

    private var previousX = 0f
    private var previousY = 0f
    private var initialDistance = 0f
    private var mode = TouchMode.NONE

    private enum class TouchMode {
        NONE, ROTATE, ZOOM
    }

    override fun onTouch(view: View, event: MotionEvent): Boolean {
        when (event.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                mode = TouchMode.ROTATE
                previousX = event.x
                previousY = event.y
            }

            MotionEvent.ACTION_POINTER_DOWN -> {
                if (event.pointerCount == 2) {
                    mode = TouchMode.ZOOM
                    initialDistance = getDistance(event)
                }
            }

            MotionEvent.ACTION_MOVE -> {
                when (mode) {
                    TouchMode.ROTATE -> {
                        val dx = event.x - previousX
                        val dy = event.y - previousY

                        renderer.cameraRotationY += dx * 0.5f
                        renderer.cameraRotationX += dy * 0.5f
                        renderer.cameraRotationX = renderer.cameraRotationX.coerceIn(-89f, 89f)

                        previousX = event.x
                        previousY = event.y
                    }

                    TouchMode.ZOOM -> {
                        if (event.pointerCount == 2) {
                            val currentDistance = getDistance(event)
                            if (initialDistance > 0) {
                                val scale = initialDistance / currentDistance
                                // Make zoom less sensitive
                                renderer.cameraDistance += (scale - 1.0f) * renderer.cameraDistance * 0.5f
                                renderer.cameraDistance = renderer.cameraDistance.coerceIn(0.1f, 1000f)
                            }
                            initialDistance = currentDistance
                        }
                    }

                    else -> {}
                }
            }

            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> {
                mode = TouchMode.NONE
            }
        }

        return true
    }

    private fun getDistance(event: MotionEvent): Float {
        val dx = event.getX(0) - event.getX(1)
        val dy = event.getY(0) - event.getY(1)
        return sqrt(dx * dx + dy * dy)
    }
}