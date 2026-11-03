#pragma once

#include "Types.h"

namespace sfm::data
{
    struct Observation
    {
        ViewId viewId{};
        FeatureId featureId{};
    };
}