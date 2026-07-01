#pragma once

#include <sfm/algorithm/ImageLoader.h>

namespace cv 
{
    class Mat;
}

namespace sfm::algorithm
{    
	class ImageLoaderCV : public ImageLoader
    {
    public:

        virtual ~ImageLoaderCV() override = default;

        virtual cv::Mat Load(const std::string& imagePath, const ImageLoadingParams& params = {}) override;
    };
}