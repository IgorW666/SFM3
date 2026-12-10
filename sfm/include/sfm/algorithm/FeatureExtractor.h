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

    struct FeatureExtractorParams {
        FeatureDensity density = FeatureDensity::DEF;
        int maxFeats = -1;
    };

    class FeatureExtractor
    {
    public:

        virtual ~FeatureExtractor() = default;

        explicit FeatureExtractor(FeatureExtractorParams params) :
            params_(params) {}

        virtual data::FeatureSet Extract(const cv::Mat& image, const cv::Mat& mask) = 0;
        virtual std::vector<data::FeatureSet> Extract(const std::vector<cv::Mat>& images, const std::vector<cv::Mat>& masks) = 0;

    //private: // Na-Uh! if its private it will not be accessible in derived classes
    protected:
        FeatureExtractorParams params_;
    };
}