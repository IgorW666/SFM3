#pragma once

#include "stdafx.h"

#include <sfm/algorithm/SiftFeatureExtractor.h>

#include <opencv2/features2d.hpp>
#include <opencv2/imgcodecs.hpp>

namespace sfm::algorithm
{
    data::FeatureSet SiftFeatureExtractor::Extract(
            const std::string& imagePath)
    {
        data::FeatureSet result;

        auto image =
            cv::imread(
                imagePath,
                cv::IMREAD_GRAYSCALE
			); // cv::IMREAD_REDUCED_COLOR_2 4 8 - wczytywanie obrazów w mniejszej rozdzielczoœci

        auto sift =
            cv::SIFT::create();

        sift->detectAndCompute(
            image,
            cv::noArray(),
            result.keypoints,
            result.descriptors);

        return result;
    }
}