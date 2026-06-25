#pragma once

#include "stdafx.h"

#include <sfm/algorithm/FeatureExtractor.h>

namespace sfm::algorithm
{
    class SiftFeatureExtractor : public FeatureExtractor
    {
    public:

        data::FeatureSet Extract(const std::string& imagePath) override;
    };
}