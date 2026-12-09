#pragma once
#include <sfm/algorithm/FeatureMatcherSIFTCpu.h>
#include <sfm/algorithm/Timer.h>

#include <opencv2/features2d.hpp>
#include <opencv2/core/ocl.hpp>

#include <limits>
#include <vector>
#include <iostream>

#include <omp.h>

// openCV BF matcher with additional LUT to filter out ambiguous matches

namespace sfm::algorithm
{    
    /*std::vector<cv::DMatch> FeatureMatcherSIFTCpu::Match(
        const data::FeatureSet& fs1,
        const data::FeatureSet& fs2,
        const data::CameraId cId1,
        const data::CameraId cId2)
    {
        Timer t(""); // smart destructor but the console format is annoying

        std::vector<cv::DMatch> matches;

        if (fs1.descriptors.empty() || fs2.descriptors.empty())
            return matches;

        cv::UMat descriptors1 = fs1.descriptors.getUMat(cv::ACCESS_READ);
        cv::UMat descriptors2 = fs2.descriptors.getUMat(cv::ACCESS_READ);

        cv::BFMatcher matcher(cv::NORM_L2, false);        

        std::vector<std::vector<cv::DMatch>> knnMatches;
        //std::cout << "0\n";
        //cv::ocl::finish();
        //std::cout << "1\n";
        matcher.knnMatch(descriptors1, descriptors2, knnMatches, 2);
        //std::cout << "2\n";
        std::vector<int> bestQuery(fs2.descriptors.rows, -1);
        std::vector<float> bestDistance(fs2.descriptors.rows, std::numeric_limits<float>::infinity());

        const float ratio = params_.LowesRatio;

        for (const auto& matchPair : knnMatches)
        {
            if (matchPair.empty())
                continue;

            const cv::DMatch& best = matchPair[0];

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

        std::cout << "FeatureMatcherOcl found: " << matches.size() << " in nodes: " << cId1 << " -> " << cId2 << "  ";

        {  // this shouldn't be necessary AAAND it doesn't help xD
            descriptors1.release();
            descriptors2.release();
            cv::ocl::finish();
            // env var set OPENCV_OPENCL_BUFFERPOOL_LIMIT=67108864 (Debugging>Environment)
        }

        return matches;
    }    */
    
    /*std::vector<cv::DMatch> FeatureMatcherSIFTCpu::Match(
        const data::FeatureSet& fs1,
        const data::FeatureSet& fs2,
        const data::CameraId cId1,
        const data::CameraId cId2)
    {
        Timer t("Feature Matching"); // destructor prints result

        std::vector<cv::DMatch> matches;

        if (fs1.descriptors.empty() || fs2.descriptors.empty())
            return matches;

        cv::BFMatcher matcher(cv::NORM_L2, false);

        std::vector<std::vector<cv::DMatch>> knnMatches;
        matcher.knnMatch(fs1.descriptors, fs2.descriptors, knnMatches, 2);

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

        std::cout << "FeatureMatcher found: " << matches.size() << " in nodes: " << cId1 << " -> " << cId2 << "  ";

        return matches;
    } */

std::vector<cv::DMatch> FeatureMatcherSIFTCpu::Match(
    const data::FeatureSet& fs1,
    const data::FeatureSet& fs2,
    const data::CameraId cId1,
    const data::CameraId cId2)
{
    Timer t("Feature Matching"); // destructor prints result

    std::vector<cv::DMatch> matches;

    if (fs1.descriptors.empty() || fs2.descriptors.empty())
        return matches;

    cv::FlannBasedMatcher matcher;

    std::vector<std::vector<cv::DMatch>> knnMatches;
    matcher.knnMatch(fs1.descriptors, fs2.descriptors, knnMatches, 2);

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

    std::cout << "FeatureMatcher found: " << matches.size() << " in nodes: " << cId1 << " -> " << cId2 << "  ";

    return matches;
}

std::vector<std::vector<cv::DMatch>> FeatureMatcherSIFTCpu::Match(const std::vector<data::FeatureSet>& fs1Vec, const data::FeatureSet& fs2, const std::vector<sfm::data::CameraId> cId1Vec, const sfm::data::CameraId cId2)
{
    Timer t("Feature Matching OMP"); // destructor prints result

    std::vector<std::vector<cv::DMatch>> matches(fs1Vec.size());
    const float ratio = params_.LowesRatio;

    // check if descriptors are not empty !!!!! << it should be checked before calling matcher_

#pragma omp parallel for //schedule(dynamic)   // in the first test schedule was slower by a margin
    for (int i = 0; i < fs1Vec.size(); i++) {

        cv::FlannBasedMatcher matcher;

        std::vector<std::vector<cv::DMatch>> knnMatches;
        matcher.knnMatch(fs1Vec[i].descriptors, fs2.descriptors, knnMatches, 2);

        // LUT indexed by trainIdx. Stores the best queryIdx and distance.
        std::vector<int> bestQuery(fs2.descriptors.rows, -1);
        std::vector<float> bestDistance(fs2.descriptors.rows, std::numeric_limits<float>::infinity());
        
        for (const auto& matchPair : knnMatches)
        {
            if (matchPair.empty()) continue;

            const cv::DMatch& best = matchPair[0];

            // Lowe's ratio test
            if (matchPair.size() >= 2)
            {
                if (best.distance >= ratio * matchPair[1].distance) continue;
            }

            const int trainIdx = best.trainIdx;

            // keep the lowest distance match for each train feature
            if (best.distance < bestDistance[trainIdx])
            {
                bestDistance[trainIdx] = best.distance;
                bestQuery[trainIdx] = best.queryIdx;
            }
        }

        int leftCamId = static_cast<int>(cId1Vec[i]);

        for (int trainIdx = 0; trainIdx < fs2.descriptors.rows; ++trainIdx)
        {
            const int queryIdx = bestQuery[trainIdx];

            if (queryIdx < 0) continue;

            matches[i].push_back(cv::DMatch(queryIdx, trainIdx, leftCamId, bestDistance[trainIdx]));
        }
    }

    return matches;
}

}