#pragma once

#include <string>

#include "Types.h"

#include <opencv2/core/mat.hpp>

namespace sfm::data
{
    struct SaliencyImage
    {
        ImageId imgId{};     // parent image Id
        cv::Mat saliency;    // CV_8U
        int threshold = 127; // uchar?        
        int parentImgWidth;
        int parentImgHeight;
    };
}