#pragma once
#include "Types.h"
#include <sfm/data/Observation.h>

namespace sfm::data
{
    struct Landmark
    {
        LandmarkId id{};
        double xyz[3] = { 0.0, 0.0, 0.0 }; // ceres friendly
        std::vector<Observation> observations; // every observation has its ViewId
    };
}