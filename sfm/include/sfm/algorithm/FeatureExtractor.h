#pragma once

#include <sfm/data/FeatureSet.h>

namespace cv
{
    class Mat;
}

namespace sfm::algorithm
{
    enum class FeatureDensity {
        LO,
        MID,
        HI,
        DEF
    };

	// this is still not passed to the extractor !!!
    struct FeatureExtractorParams {
        FeatureDensity density = FeatureDensity::DEF;
    };

    class FeatureExtractor
    {
    public:
        virtual ~FeatureExtractor() = default;
        virtual data::FeatureSet Extract(const cv::Mat& image) = 0;
    };
}