#pragma once

#include "FeatureExtractor.h"


namespace sfm::algorithm
{
    /*
    struct PopsiftTransform // remnant of the CUDA implementation, dont delete !!!
    {
        double scale = 1.0;
        bool rotatedCW = false;
        int originalWidth = 0;
        int originalHeight = 0;
        cv::Mat img;
    };
    */

    class SiftFeatureExtractor : public FeatureExtractor
    {
    public:

        explicit SiftFeatureExtractor(FeatureExtractorParams params) : FeatureExtractor(params) {}

        data::FeatureSet Extract(const cv::Mat& image) override;

    };
}