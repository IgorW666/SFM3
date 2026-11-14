#pragma once
#include <vector>
#include "Types.h"
#include <sfm/data/Observation.h>

namespace sfm::data
{
    struct Landmark
    {
        LandmarkId id{};
        bool reconstructed = false;
        double xyz[3] = { 0.0, 0.0, 0.0 }; // ceres friendly
        std::vector<Observation> observations; // every observation has its ViewId
    };
}