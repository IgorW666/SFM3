#pragma once

#include <vector>

#include <opencv2/core/mat.hpp>
#include <opencv2/core/types.hpp>

namespace sfm::data
{
    struct FeatureSet
    {
        // adding those 2 should ease up things
        // sfm::data::CameraId fromId;
        // sfm::data::CameraId toId;
        std::vector<cv::KeyPoint> keypoints;
        cv::Mat descriptors;
    };
}