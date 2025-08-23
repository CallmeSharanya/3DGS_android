# Sets the minimum version of CMake required to build the native library.
cmake_minimum_required(VERSION 3.22.1)

# Declares the project name.
project("gaussiansplatting")

# Add our third-party directory to the include path so we can find glm and happly
include_directories(third_party)

# Add all of our C++ source files to the library.
add_library(
        gaussiansplatting       # This is the name of our library.
        SHARED                  # Specifies a shared library (.so file).
        native-lib.cpp
        PlyLoader.cpp
        RendererGLES.cpp
)

# --- THIS IS THE CRUCIAL PART THAT FIXES THE ERROR ---

# Find the Android logging library
find_library(
        log-lib
        log
)

# Find the OpenGL ES version 3 library
find_library(
        glesv3-lib
        GLESv3
)

# Link our library against the logging and GLESv3 libraries
target_link_libraries(
        gaussiansplatting
        ${log-lib}
        ${glesv3-lib}  # <-- This line tells the linker where to find the gl... functions
)