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

    // trying to make everything universal but this didn't work as intended
    //struct SiftFeatureExtractorParams : FeatureExtractorParams {
    //    bool convertToRootSift = true;
    //};

    class SiftFeatureExtractor : public FeatureExtractor
    {
    public:
        explicit SiftFeatureExtractor(FeatureExtractorParams params) : FeatureExtractor(params) {}
        //explicit SiftFeatureExtractor(SiftFeatureExtractorParams params) : FeatureExtractor(params) {}

        data::FeatureSet Extract(const cv::Mat& image, const cv::Mat& mask) override;

        void setConvertToRootSift(bool val); // dont know how to do it via Params so this will have to do for now

    private:
        bool convertToRootSift_ = true;
    };
}