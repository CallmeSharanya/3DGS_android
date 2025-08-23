// in PlyLoader.h

#ifndef PLYLOADER_H
#define PLYLOADER_H

#include <string>
#include <vector>

// This struct now holds ALL the data for one Gaussian.
struct GaussianData {
    float x, y, z;
    float f_dc_0, f_dc_1, f_dc_2;
    float opacity;
    float scale_0, scale_1, scale_2;
    float rot_0, rot_1, rot_2, rot_3;
    // We will ignore f_rest_* for now to keep it simpler
};

class PlyLoader {
public:
    // The function now returns a vector of these structs
    static std::vector<GaussianData> loadPly(const std::string& path);
};

#endif //PLYLOADER_H