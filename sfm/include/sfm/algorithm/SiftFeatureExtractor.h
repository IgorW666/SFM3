#pragma once

#include "FeatureExtractor.h"

namespace sfm::algorithm
{
    class SiftFeatureExtractor
        : public FeatureExtractor
    {
    public:

        data::FeatureSet Extract(
            const std::string& imagePath) override;
    };
}