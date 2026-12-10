#pragma once

#include <string>

#include "Types.h"

namespace sfm::data
{
    struct Image
    {
        ImageId id{};

        std::string path;

        int width{};
        int height{};

        // cv::Mat miniature ?
        // bool featuresExtracted = false ?
    };
}