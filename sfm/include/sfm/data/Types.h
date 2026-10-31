#pragma once

#include <cstdint>

namespace sfm::data
{
    // those 3 actually reference the same thing
    using ImageId = uint32_t;
    using CameraId = uint32_t;
    using ViewId = uint32_t;

    using LandmarkId = uint32_t;
    using FeatureId = uint32_t; // this is not a unique id, its per View
}
