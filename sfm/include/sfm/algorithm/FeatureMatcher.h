#pragma once
#include <sfm/data/FeatureSet.h>
#include <sfm/data/Types.h>

namespace sfm::algorithm
{
    struct FeatureMatchingParams {
        float LowesRatio = 0.8f;
        bool symmetricMatching = false;
        bool gms = false;
        bool rootSIFT = false; // bold of me to assume there will be only SIFT (would love to have AKAZE and SuperPoint)
    };

    class FeatureMatcher
    {
    public:
        virtual ~FeatureMatcher() = default;
        virtual std::vector<cv::DMatch> Match(const data::FeatureSet& fs1, const data::FeatureSet& fs2, const data::CameraId cId1, const data::CameraId cId2) = 0;
        virtual std::vector<std::vector<cv::DMatch>> Match(const std::vector<data::FeatureSet>& fs1, const data::FeatureSet& fs2, const std::vector<sfm::data::CameraId> cId1, const sfm::data::CameraId cId2) = 0;
    };
}
