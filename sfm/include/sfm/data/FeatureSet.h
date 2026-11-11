#pragma once

#include <vector>

#include <opencv2/core/mat.hpp> // fwd declarations will not work here because vector needs to know the size of stored variable
#include <opencv2/core/types.hpp>
#include <sfm/data/Types.h>

namespace sfm::data
{
    struct FeatureSet
    {
        sfm::data::ImageId imgId; // was ViewId but i think its more natural to tie it to image
        std::vector<cv::KeyPoint> keypoints;
        cv::Mat descriptors;
    };
}