#pragma once
#include "Types.h"
#include <sfm/data/Observation.h>

namespace sfm::data
{
    struct Landmark
    {
        LandmarkId id{};

        // maybe cv::Mat? or cv::Point3d?
        double x{};
        double y{};
        double z{};

        std::vector<Observation> observations; // unordered_map convenient but slow, vector may be contigous and fast but a little bit "uncertain"
    };
}