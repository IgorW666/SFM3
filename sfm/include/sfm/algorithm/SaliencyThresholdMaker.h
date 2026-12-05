#pragma once

#include <string>

namespace cv
{
    class Mat;
}

// no interface/base class here, just a simple thresholding class to hide opencv code from Nodes
namespace sfm::algorithm
{
    struct SaliencyThresholdParams
    {
        int threshold = 200; // uchar?        
        int parentImgWidth;
        int parentImgHeight;
    };

    class SaliencyThresholdMaker
    {
    public:        
        cv::Mat Make(const cv::Mat& saliencyImg, const SaliencyThresholdParams& params = {});
    };
}