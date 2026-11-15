#pragma once
#include <sfm/algorithm/FeatureMatcherSIFTCpu.h>
#include <opencv2/features2d.hpp>

#include <limits>
#include <vector>
#include <iostream>

// using openCV BF matcher with additional LUT to filter out ambiguous matches

namespace sfm::algorithm
{
    std::vector<cv::DMatch> FeatureMatcherSIFTCpu::Match(
        const data::FeatureSet& fs1,
        const data::FeatureSet& fs2,
        const data::CameraId cId1,
        const data::CameraId cId2)
    {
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

            //matches.push_back(cv::DMatch(queryIdx, trainIdx, bestDistance[trainIdx]));
            matches.push_back(cv::DMatch(queryIdx, trainIdx, leftCamId, bestDistance[trainIdx]));
        }

        std::cout << "FeatureMatcher found: " << matches.size() << " in nodes: " << cId1 << " -> " << cId2 << "\n";

        return matches;
    }

    /*std::vector<cv::DMatch> FeatureMatcherSIFTCpu::Match(
        const data::FeatureSet& fs1,
        const data::FeatureSet& fs2,
        const data::CameraId cId1,
        const data::CameraId cId2)
    {
        std::vector<cv::DMatch> matches;

        if (fs1.descriptors.empty() || fs2.descriptors.empty())
            return matches;

        cv::BFMatcher matcher(cv::NORM_L2, true);

        std::vector<std::vector<cv::DMatch>> knnMatches;
        matcher.knnMatch(fs1.descriptors, fs2.descriptors, knnMatches, 1);       

        int leftCamId = static_cast<int>(cId1);

        for (auto& m : knnMatches) {
            if (!m.size()) continue;
            matches.push_back(cv::DMatch(m[0].queryIdx, m[0].trainIdx, leftCamId, m[0].distance));
        }

        std::cout << "FeatureMatcher found: " << matches.size() << " in nodes: " << cId1 << " -> " << cId2 << "\n";

        return matches;
    }*/

}

/*namespace sfm::algorithm
{
    std::vector<cv::DMatch> FeatureMatcherSIFTCpu::Match(
        const data::FeatureSet& fs1,
        const data::FeatureSet& fs2,
        const data::CameraId cId1,
        const data::CameraId cId2)
    {
        //std::vector<data::Landmark> landmarks;
        std::vector<cv::DMatch> landmarks;

        if (fs1.descriptors.empty() || fs2.descriptors.empty())
            return landmarks;

        cv::BFMatcher matcher(cv::NORM_L2, false);

        std::vector<std::vector<cv::DMatch>> knnMatches;
        matcher.knnMatch(fs1.descriptors, fs2.descriptors, knnMatches, 2);

        // LUT indexed by trainIdx. Stores the best queryIdx and distance.
        std::vector<int> bestQuery(fs2.descriptors.rows, -1);
        std::vector<float> bestDistance(fs2.descriptors.rows, std::numeric_limits<float>::infinity());

        const float ratio = params_.LowesRatio;

        for (const auto& matches : knnMatches)
        {
            if (matches.empty())
                continue;

            const cv::DMatch& best = matches[0];

            // lrt
            if (matches.size() >= 2)
            {
                if (best.distance >= ratio * matches[1].distance)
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

        data::LandmarkId landmarkId = 0;

        for (int trainIdx = 0; trainIdx < fs2.descriptors.rows; ++trainIdx)
        {
            const int queryIdx = bestQuery[trainIdx];

            if (queryIdx < 0)
                continue;

            data::Landmark landmark;
            landmark.id = landmarkId++;

            landmark.observations.push_back(
                { cId1, static_cast<data::FeatureId>(queryIdx) });

            landmark.observations.push_back(
                { cId2, static_cast<data::FeatureId>(trainIdx) });

            landmarks.push_back(std::move(landmark));
        }

        return landmarks;
    }
}*/

/*
#pragma once
#include <sfm/algorithm/FeatureMatcherSIFTCpu.h>
#include <opencv2/features2d.hpp>

namespace sfm::algorithm
{
    std::vector<data::Landmark> FeatureMatcherSIFTCpu::Match(const data::FeatureSet& fs1, const data::FeatureSet& fs2, const data::CameraId cId1, const data::CameraId cId2)
    {
        std::vector<data::Landmark> landmarks;

        if (fs1.descriptors.empty() || fs2.descriptors.empty())
        {
            return landmarks;
        }

        cv::BFMatcher matcher(cv::NORM_L2, false);

        std::vector<std::vector<cv::DMatch>> knnMatches;
        matcher.knnMatch(fs1.descriptors, fs2.descriptors, knnMatches, 2);

        std::vector<cv::DMatch> goodMatches;
        for (const auto& matches : knnMatches)
        {
            if (matches.size() == 2)
            {
                if (matches[0].distance < params_.LowesRatio * matches[1].distance)
                {
                    goodMatches.push_back(matches[0]);
                }
            }
            else if (matches.size() == 1)
            {
                goodMatches.push_back(matches[0]);
            }
        }

        int landmarkId = 0;

        for (const auto& match : goodMatches)
        {
            data::Landmark landmark;
            landmark.observations.push_back({ cId1, static_cast<data::FeatureId>(match.queryIdx) });
            landmark.observations.push_back({ cId2, static_cast<data::FeatureId>(match.trainIdx) });
            landmark.id = static_cast<data::LandmarkId>(landmarkId++);
            landmarks.push_back(landmark);
        }

        return landmarks;
    }
}
*/

/*#include <sfm/algorithm/FeatureMatcherSIFTCpu.h>

#include <xsimd/xsimd.hpp>
#include <opencv2/core.hpp>

#include <limits>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace sfm::algorithm
{
    namespace
    {
        struct NearestTwo
        {
            int bestIndex = -1;
            float bestDistance = std::numeric_limits<float>::infinity();
            float secondDistance = std::numeric_limits<float>::infinity();
        };

        // Squared Euclidean distance between two 128-dimensional SIFT descriptors.
        inline float SquaredL2(const float* a, const float* b)
        {
            using Batch = xsimd::batch<float>;
            constexpr std::size_t BatchSize = Batch::size;

            Batch sum(0.0f);
            std::size_t k = 0;

            for (; k + BatchSize <= 128; k += BatchSize)
            {
                const Batch va = Batch::load_unaligned(a + k);
                const Batch vb = Batch::load_unaligned(b + k);
                const Batch diff = va - vb;

                sum += diff * diff;
            }

            float distance = xsimd::reduce_add(sum);

            // Scalar tail for SIMD widths that do not divide 128.
            for (; k < 128; ++k)
            {
                const float diff = a[k] - b[k];
                distance += diff * diff;
            }

            return distance;
        }

        // For every query descriptor, find its two nearest train descriptors.
        std::vector<NearestTwo> FindNearestTwo(
            const cv::Mat& query,
            const cv::Mat& train)
        {
            std::vector<NearestTwo> result(query.rows);

#pragma omp parallel for schedule(static)
            for (int i = 0; i < query.rows; ++i)
            {
                const float* queryDescriptor = query.ptr<float>(i);
                NearestTwo nearest;

                for (int j = 0; j < train.rows; ++j)
                {
                    const float* trainDescriptor = train.ptr<float>(j);
                    const float distance =
                        SquaredL2(queryDescriptor, trainDescriptor);

                    if (distance < nearest.bestDistance)
                    {
                        nearest.secondDistance = nearest.bestDistance;
                        nearest.bestDistance = distance;
                        nearest.bestIndex = j;
                    }
                    else if (distance < nearest.secondDistance)
                    {
                        nearest.secondDistance = distance;
                    }
                }

                result[i] = nearest;
            }

            return result;
        }

        inline bool PassesLoweRatio(
            const NearestTwo& nearest,
            float ratioSquared)
        {
            if (nearest.bestIndex < 0)
                return false;

            // If there is only one candidate, its second-best distance is infinity.
            return nearest.bestDistance <
                ratioSquared * nearest.secondDistance;
        }
    }

    std::vector<data::Landmark> FeatureMatcherSIFTCpu::Match(
        const data::FeatureSet& fs1,
        const data::FeatureSet& fs2,
        const data::CameraId cId1,
        const data::CameraId cId2)
    {
        std::vector<data::Landmark> landmarks;

        const cv::Mat& descriptors1 = fs1.descriptors;
        const cv::Mat& descriptors2 = fs2.descriptors;

        if (descriptors1.empty() || descriptors2.empty())
            return landmarks;

        // This implementation is specifically for CV_32F SIFT descriptors.
        CV_Assert(descriptors1.type() == CV_32FC1);
        CV_Assert(descriptors2.type() == CV_32FC1);
        CV_Assert(descriptors1.cols == 128);
        CV_Assert(descriptors2.cols == 128);

        const float ratioSquared =
            params_.LowesRatio * params_.LowesRatio;

        // Forward: descriptors1 -> descriptors2.
        const auto forward =
            FindNearestTwo(descriptors1, descriptors2);

        // Reverse: descriptors2 -> descriptors1.
        const auto reverse =
            FindNearestTwo(descriptors2, descriptors1);

        landmarks.reserve(std::min(descriptors1.rows, descriptors2.rows));

        data::LandmarkId landmarkId = 0;

        for (int i = 0; i < descriptors1.rows; ++i)
        {
            const NearestTwo& f = forward[i];

            if (!PassesLoweRatio(f, ratioSquared))
                continue;

            const int j = f.bestIndex;
            const NearestTwo& r = reverse[j];

            // Require reciprocal nearest-neighbor agreement and ratio-test success
            // in both directions. This enforces global one-to-one correspondence.
            if (r.bestIndex != i)
                continue;

            if (!PassesLoweRatio(r, ratioSquared))
                continue;

            data::Landmark landmark;
            landmark.id = landmarkId++;
            landmark.observations.push_back(
                { cId1, static_cast<data::FeatureId>(i) });
            landmark.observations.push_back(
                { cId2, static_cast<data::FeatureId>(j) });

            landmarks.push_back(std::move(landmark));
        }

        return landmarks;
    }
}*/


/**/