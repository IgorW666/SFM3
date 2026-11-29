#pragma once
#include <sfm/algorithm/FeatureMatcher.h>

namespace sfm::algorithm
{
    class FeatureMatcherSIFTOcl : public FeatureMatcher
    {
    public:
        explicit FeatureMatcherSIFTOcl(const FeatureMatchingParams& params) : params_(params) {}
        std::vector<cv::DMatch> Match(const data::FeatureSet& fs1, const data::FeatureSet& fs2, const sfm::data::CameraId cId1, const sfm::data::CameraId cId2) override;
    private:
        FeatureMatchingParams params_;
    };
}