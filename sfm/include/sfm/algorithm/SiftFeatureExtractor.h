#pragma once

#include "FeatureExtractor.h"


namespace sfm::algorithm
{
    struct PopsiftTransform // to chyba bedzie do zmiany
    {
        double scale = 1.0;
        bool rotatedCW = false;
        int originalWidth = 0;
        int originalHeight = 0;
        cv::Mat img;
    };

    enum class FeatureDensity // to chyba bedzie do przeniesienia gdzies "wyzej"
    {
        LO,
        MID,
        HI,
        DEF
    };


    class SiftFeatureExtractor
        : public FeatureExtractor
    {
    public:

        data::FeatureSet Extract(
            const cv::Mat& image) override;
    };
}