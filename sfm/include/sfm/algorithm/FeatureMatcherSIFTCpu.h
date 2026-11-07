#pragma once
//#include <sfm/data/FeatureSet.h>
#include <sfm/algorithm/FeatureMatcher.h>

namespace sfm::algorithm
{
    class FeatureMatcherSIFTCpu : public FeatureMatcher
    {
    public:                
		
        explicit FeatureMatcherSIFTCpu(const FeatureMatchingParams& params) : params_(params) {}
        //std::vector<data::Landmark> Match(const data::FeatureSet& fs1, const data::FeatureSet& fs2, const sfm::data::CameraId cId1, const sfm::data::CameraId cId2) override;
        std::vector<cv::DMatch> Match(const data::FeatureSet& fs1, const data::FeatureSet& fs2, const sfm::data::CameraId cId1, const sfm::data::CameraId cId2) override;

    private:
        FeatureMatchingParams params_;
    };
}