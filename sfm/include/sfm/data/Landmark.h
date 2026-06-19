#pragma once

#include "Types.h"

namespace sfm::data
{
    struct Landmark
    {
        LandmarkId id{};

        double x{};
        double y{};
        double z{};
    };
}