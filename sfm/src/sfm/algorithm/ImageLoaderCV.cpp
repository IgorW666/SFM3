//#include <stdafx.h>

#include <opencv2/imgcodecs.hpp>

#include <sfm/algorithm/ImageLoaderCV.h>

cv::Mat sfm::algorithm::ImageLoaderCV::Load(
    const std::string& imagePath,
    const ImageLoadingParams& params)
{
    const int flags = params.convertToGray
        ? cv::IMREAD_GRAYSCALE
        : cv::IMREAD_COLOR;

    return cv::imread(imagePath, flags | cv::IMREAD_IGNORE_ORIENTATION);
}