#pragma once

#include <sfm/data/FeatureSet.h>

namespace sfm::algorithms
{
    class FeatureExtractor
    {
    public:

        virtual ~FeatureExtractor() = default;

        virtual data::FeatureSet Extract(
            const std::string& imagePath) = 0;
    };
}