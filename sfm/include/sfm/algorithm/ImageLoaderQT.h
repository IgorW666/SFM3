#pragma once

#include <sfm/algorithm/ImageLoader.h>

namespace cv
{
    class Mat;
}

namespace sfm::algorithm
{
	class ImageLoaderQT : public ImageLoader
    {
    public:

        virtual ~ImageLoaderQT() = default;

        virtual cv::Mat Load(const std::string& imagePath, const ImageLoadingParams& params = {}) override;
        virtual std::vector<cv::Mat> Load(const std::vector<std::string> imagePaths, const ImageLoadingParams& params = {}) override;
    };
}