#pragma once

#include <sfm/algorithm/IImageMasker.h>

#include <opencv2/dnn.hpp>

#include <string>

namespace sfm::algorithm
{
    // masks a single image using u2net via cv::dnn module
    // preferably with openCL backend but lets not be greedy for now and stay with cpu backend

    class ImageMaskerU2Net : public IImageMasker
    {
    public:
        ImageMaskerU2Net();
        ~ImageMaskerU2Net() override = default;

        cv::Mat Mask(const cv::Mat img, const ImageMaskingParams& params = {}) override;
    private:
        // onnx session, env or whatever is needed to keep the net from loading from hdd every iteration
        cv::dnn::Net net_;
    };
}