#pragma once

#include <vector>

#include <opencv2/core/mat.hpp>
#include <opencv2/core/types.hpp>

namespace sfm::data
{
    struct FeatureSet
    {
        std::vector<cv::KeyPoint> keypoints;
        cv::Mat descriptors;
    };
}