#pragma once

#include <string>

namespace cv
{
    class Mat;
}

// base class for image loaders, can be implemented using OpenCV, Qt, or any other library
namespace sfm::algorithm
{
    struct ImageLoadingParams
    {
        bool convertToGray{ false };
        float scaleFactor{ 1.0f };
    };

    class ImageLoader
    {
    public:
        virtual ~ImageLoader() = default;
        virtual cv::Mat Load(const std::string& imagePath, const ImageLoadingParams& params = {}) = 0;       
        virtual std::vector<cv::Mat> Load(const std::vector<std::string> imagePaths, const ImageLoadingParams& params = {}) = 0;
    };
}