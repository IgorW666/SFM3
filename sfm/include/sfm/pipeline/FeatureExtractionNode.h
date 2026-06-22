#pragma once

#include "PipelineNode.h"

namespace sfm::algorithm
{
    class FeatureExtractor;
}

namespace sfm::pipeline
{
    class FeatureExtractionNode
        : public PipelineNode
    {
    public:

        explicit FeatureExtractionNode(algorithm::FeatureExtractor& extractor);

        void Execute(PipelineContext& context) override;

    private:

        algorithm::FeatureExtractor& extractor_;
    };
}