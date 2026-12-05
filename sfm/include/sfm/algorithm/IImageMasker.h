#pragma once

#include <string>

namespace cv
{
    class Mat;
}

namespace sfm::algorithm
{
    struct ImageMaskingParams
    {
        //...
    };

    class IImageMasker
    {
    public:
        virtual ~IImageMasker() = default;
        virtual cv::Mat Mask(const cv::Mat img, const ImageMaskingParams& params = {}) = 0;
    };
}