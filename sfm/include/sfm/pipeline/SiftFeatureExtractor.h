#pragma once

#include "FeatureExtractor.h"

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