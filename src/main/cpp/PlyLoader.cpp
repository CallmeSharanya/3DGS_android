// In PlyLoader.cpp

#include "PlyLoader.h" // Make sure this is .h, not .hh if you named it that way
#include "happly.h"
#include <android/log.h>
#include <iostream>
#include <limits> // Required for numeric_limits

#define LOG_TAG "PlyLoader"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

std::vector<GaussianData> PlyLoader::loadPly(const std::string& path) {
    std::vector<GaussianData> gaussians;
    try {
        happly::PLYData plyIn(path);

        std::vector<double> x = plyIn.getElement("vertex").getProperty<double>("x");
        std::vector<double> y = plyIn.getElement("vertex").getProperty<double>("y");
        std::vector<double> z = plyIn.getElement("vertex").getProperty<double>("z");
        // ... (all the other getProperty calls are the same)
        std::vector<float> f_dc_0 = plyIn.getElement("vertex").getProperty<float>("f_dc_0");
        std::vector<float> f_dc_1 = plyIn.getElement("vertex").getProperty<float>("f_dc_1");
        std::vector<float> f_dc_2 = plyIn.getElement("vertex").getProperty<float>("f_dc_2");
        std::vector<float> opacity = plyIn.getElement("vertex").getProperty<float>("opacity");
        std::vector<float> scale_0 = plyIn.getElement("vertex").getProperty<float>("scale_0");
        std::vector<float> scale_1 = plyIn.getElement("vertex").getProperty<float>("scale_1");
        std::vector<float> scale_2 = plyIn.getElement("vertex").getProperty<float>("scale_2");
        std::vector<float> rot_0 = plyIn.getElement("vertex").getProperty<float>("rot_0");
        std::vector<float> rot_1 = plyIn.getElement("vertex").getProperty<float>("rot_1");
        std::vector<float> rot_2 = plyIn.getElement("vertex").getProperty<float>("rot_2");
        std::vector<float> rot_3 = plyIn.getElement("vertex").getProperty<float>("rot_3");


        size_t gaussianCount = x.size();
        gaussians.reserve(gaussianCount);

        // --- NEW: Bounding Box Calculation ---
        float min_x = std::numeric_limits<float>::max(), max_x = std::numeric_limits<float>::lowest();
        float min_y = std::numeric_limits<float>::max(), max_y = std::numeric_limits<float>::lowest();
        float min_z = std::numeric_limits<float>::max(), max_z = std::numeric_limits<float>::lowest();
        // --- END NEW ---

        for (size_t i = 0; i < gaussianCount; ++i) {
            GaussianData g;
            g.x = static_cast<float>(x[i]);
            g.y = static_cast<float>(y[i]);
            g.z = static_cast<float>(z[i]);
            // ... (packing all other properties is the same)
            g.f_dc_0 = f_dc_0[i];
            g.f_dc_1 = f_dc_1[i];
            g.f_dc_2 = f_dc_2[i];
            g.opacity = opacity[i];
            g.scale_0 = scale_0[i];
            g.scale_1 = scale_1[i];
            g.scale_2 = scale_2[i];
            g.rot_0 = rot_0[i];
            g.rot_1 = rot_1[i];
            g.rot_2 = rot_2[i];
            g.rot_3 = rot_3[i];

            gaussians.push_back(g);

            // --- NEW: Update Bounding Box ---
            min_x = std::min(min_x, g.x); max_x = std::max(max_x, g.x);
            min_y = std::min(min_y, g.y); max_y = std::max(max_y, g.y);
            min_z = std::min(min_z, g.z); max_z = std::max(max_z, g.z);
            // --- END NEW ---
        }

        // --- NEW: Log the Bounding Box Info ---
        float center_x = (min_x + max_x) / 2.0f;
        float center_y = (min_y + max_y) / 2.0f;
        float center_z = (min_z + max_z) / 2.0f;
        float size_x = max_x - min_x;
        float size_y = max_y - min_y;
        float size_z = max_z - min_z;
        float max_dim = std::max({size_x, size_y, size_z});

        LOGI("Model Bounding Box:");
        LOGI("Center: (%.2f, %.2f, %.2f)", center_x, center_y, center_z);
        LOGI("Size: (%.2f, %.2f, %.2f)", size_x, size_y, size_z);
        LOGI("Max Dimension: %.2f", max_dim);
        // --- END NEW ---

        LOGI("Successfully loaded and parsed %zu Gaussians.", gaussians.size());

    } catch (const std::exception& e) {
        LOGE("Error loading PLY file: %s", e.what());
    }
    return gaussians;
}