#pragma once

#include "Types.h"

namespace sfm::data
{
    struct Camera
    {
        CameraId id{};

        double fx{};
        double fy{};

        double cx{};
        double cy{};
    };
}