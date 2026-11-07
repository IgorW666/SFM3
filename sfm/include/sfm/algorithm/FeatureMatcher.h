#pragma once
#include <sfm/data/FeatureSet.h>
#include <sfm/data/Types.h>
//#include <sfm/data/Camera.h>
//#include <sfm/data/Landmark.h>

//namespace cv {
//    class DMatch;
//}

//namespace sfm::data {
//    class FeatureSet;
//}

namespace sfm::algorithm
{
    struct FeatureMatchingParams {
        float LowesRatio = 0.8f;
        bool symmetricMatching = false;
        bool gms = false;
        bool rootSIFT = false; // bold of me to assume there will be only SIFT
    };

    class FeatureMatcher
    {
    public:
        virtual ~FeatureMatcher() = default;
        //virtual std::vector<data::Landmark> Match(const data::FeatureSet& fs1, const data::FeatureSet& fs2, const data::CameraId cId1, const data::CameraId cId2) = 0;
        virtual std::vector<cv::DMatch> Match(const data::FeatureSet& fs1, const data::FeatureSet& fs2, const data::CameraId cId1, const data::CameraId cId2) = 0;
    };
}
