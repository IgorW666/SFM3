#pragma once
#include <sfm/algorithm/IFeatureMatchesFilter.h>

namespace sfm::algorithm
{   
    class FeatureMatchesFilterGMS : IFeatureMatchesFilter
    {
    public:
        explicit FeatureMatchesFilterGMS(const FeatureMatchesFilteringParams& params) : params_(params) {}
        void Filter(std::vector<cv::DMatch>& matchesInOut, const sfm::data::FeatureSet& fs1, const sfm::data::FeatureSet& fs2) override;
    
    private:
        FeatureMatchesFilteringParams params_;
    };
}
