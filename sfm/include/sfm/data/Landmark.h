#pragma once
#include "Types.h"
#include <sfm/data/Observation.h>

namespace sfm::data
{
    struct Landmark
    {
        LandmarkId id{};

        // maybe cv::Mat? or cv::Point3d? or double xyz[3] for ceres?
        //double x{};
        //double y{};
        //double z{};
        double xyz[3] = { 0.0, 0.0, 0.0 };

        std::vector<Observation> observations; // unordered_map convenient but slow, vector may be contigous and fast but a little bit "uncertain"
    };
}