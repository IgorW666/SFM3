#pragma once

#include "PipelineNode.h"

namespace sfm::algorithms
{
    class FeatureExtractor;
}

namespace sfm::pipeline
{
    class FeatureExtractionNode
        : public PipelineNode
    {
    public:

        explicit FeatureExtractionNode(
            algorithms::FeatureExtractor& extractor);

        void Execute(
            PipelineContext& context) override;

    private:

        algorithms::FeatureExtractor& extractor_;
    };
}