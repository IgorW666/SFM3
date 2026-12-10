#include <opencv2/imgcodecs.hpp>
#include <sfm/algorithm/ImageLoaderCV.h>
#include <omp.h>

cv::Mat sfm::algorithm::ImageLoaderCV::Load(
    const std::string& imagePath,
    const ImageLoadingParams& params)
{
    const int flags = params.convertToGray
        ? cv::IMREAD_GRAYSCALE
        : cv::IMREAD_COLOR;

    return cv::imread(imagePath, flags | cv::IMREAD_IGNORE_ORIENTATION);
}

// vector of paths sets the order of images in the returned vector
std::vector<cv::Mat> sfm::algorithm::ImageLoaderCV::Load(
    const std::vector<std::string> imagePaths,
    const ImageLoadingParams& params)
{
    const int size = imagePaths.size();
    std::vector<cv::Mat> imgs(size);

    const int flags = params.convertToGray
        ? cv::IMREAD_GRAYSCALE
        : cv::IMREAD_COLOR;

#pragma omp parallel for schedule(dynamic)
    for (int i = 0; i < size; i++) {        
        imgs[i] = std::move(cv::imread(imagePaths[i], flags | cv::IMREAD_IGNORE_ORIENTATION)); // std::move ??
    }

    return imgs;
}
