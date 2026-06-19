#pragma once
#include "stdafx.h"
#include "../../../../sfm/include/sfm/pipeline/FeatureExtractor.h"

namespace sfm::algorithms
{
    class SiftFeatureExtractor
        : public FeatureExtractor
    {
    public:

        data::FeatureSet Extract(
            const std::string& imagePath) override;
    };
}