#pragma once

#include "Types.h"

namespace sfm::data
{
    struct Pose
    {
        double rotation[4]{};
        double translation[3]{};
    };

    struct View
    {
        ViewId id{};

        ImageId imageId{};
        CameraId cameraId{};

        bool registered{ false };

        Pose pose{};
    };
}