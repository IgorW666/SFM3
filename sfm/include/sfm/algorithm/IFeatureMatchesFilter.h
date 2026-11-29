#pragma once
#include <sfm/data/FeatureSet.h>
#include <sfm/data/Types.h>

namespace sfm::algorithm
{
    struct FeatureMatchesFilteringParams {    
        cv::Size img1Size;
        cv::Size img2Size;

        bool gms = false;        
    };

    class IFeatureMatchesFilter
    {
    public:
        virtual ~IFeatureMatchesFilter() = default;
        virtual void Filter(std::vector<cv::DMatch>& matchesInOut, const sfm::data::FeatureSet& fs1, const sfm::data::FeatureSet& fs2) = 0;

    protected:
        FeatureMatchesFilteringParams params_;
    };
}
