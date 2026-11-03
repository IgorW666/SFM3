#pragma once

#include <sfm/data/FeatureSet.h>

namespace cv
{
    class Mat;
}

namespace sfm::algorithm
{
    class FeatureExtractor
    {
    public:
        virtual ~FeatureExtractor() = default;
        virtual data::FeatureSet Extract(const cv::Mat& image) = 0;
    };
}