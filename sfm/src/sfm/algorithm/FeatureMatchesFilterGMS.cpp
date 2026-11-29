#pragma once

#include <sfm/algorithm/FeatureMatchesFilterGMS.h>
#include <sfm/algorithm/Timer.h>
#include <opencv2/xfeatures2d.hpp>
//#include <iostream> timer has it

namespace sfm::algorithm
{
    void FeatureMatchesFilterGMS::Filter(
        std::vector<cv::DMatch>& matchesInOut,
        const sfm::data::FeatureSet& fs1,
        const sfm::data::FeatureSet& fs2) {

        Timer t("");

        if (matchesInOut.size() <= 1) {
            std::cout << "FeatureMatchesFilterGMS: nothing to filter\n";
            return;
        }

        std::vector<cv::DMatch> filtered;

        cv::xfeatures2d::matchGMS(
            params_.img1Size,
            params_.img2Size,
            fs1.keypoints,
            fs2.keypoints,
            matchesInOut,
            filtered,
            false, // with rotation
            false, // with scale
            6.0    // threshold factor
        );

        std::cout << "FeatureMatchesFilterGMS rejected: " << matchesInOut.size() - filtered.size() << " "; // timer...

        matchesInOut = std::move(filtered);
    }
}