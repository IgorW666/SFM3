#pragma once
#include <sfm/algorithm/FeatureMatcherSIFTOcl.h>
#include <opencv2/features2d.hpp>
#include <opencv2/core/ocl.hpp>

#include <limits>
#include <vector>
#include <iostream>

namespace sfm::algorithm
{
    std::vector<cv::DMatch> FeatureMatcherSIFTOcl::Match(
        const data::FeatureSet& fs1,
        const data::FeatureSet& fs2,
        const data::CameraId cId1,
        const data::CameraId cId2)
    {
        std::vector<cv::DMatch> matches;

        if (fs1.descriptors.empty() || fs2.descriptors.empty())
            return matches;

        // Convert descriptors to UMat for OpenCL acceleration
        cv::UMat descriptors1 = fs1.descriptors.getUMat(cv::ACCESS_READ);
        cv::UMat descriptors2 = fs2.descriptors.getUMat(cv::ACCESS_READ);

        cv::BFMatcher matcher(cv::NORM_L2, false);

        std::vector<std::vector<cv::DMatch>> knnMatches;
        matcher.knnMatch(descriptors1, descriptors2, knnMatches, 2);

        // LUT indexed by trainIdx. Stores the best queryIdx and distance.
        std::vector<int> bestQuery(fs2.descriptors.rows, -1);
        std::vector<float> bestDistance(fs2.descriptors.rows, std::numeric_limits<float>::infinity());

        const float ratio = params_.LowesRatio;

        for (const auto& matchPair : knnMatches)
        {
            if (matchPair.empty())
                continue;

            const cv::DMatch& best = matchPair[0];

            // Lowe's ratio test
            if (matchPair.size() >= 2)
            {
                if (best.distance >= ratio * matchPair[1].distance)
                    continue;
            }

            const int trainIdx = best.trainIdx;

            // keep the lowest distance match for each train feature
            if (best.distance < bestDistance[trainIdx])
            {
                bestDistance[trainIdx] = best.distance;
                bestQuery[trainIdx] = best.queryIdx;
            }
        }

        int leftCamId = static_cast<int>(cId1);

        for (int trainIdx = 0; trainIdx < fs2.descriptors.rows; ++trainIdx)
        {
            const int queryIdx = bestQuery[trainIdx];

            if (queryIdx < 0)
                continue;

            matches.push_back(cv::DMatch(queryIdx, trainIdx, leftCamId, bestDistance[trainIdx]));
        }

        std::cout << "FeatureMatcherOcl found: " << matches.size() << " in nodes: " << cId1 << " -> " << cId2 << "\n";

        return matches;
    }
}