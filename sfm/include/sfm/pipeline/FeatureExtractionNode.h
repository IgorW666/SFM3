#pragma once

#include "PipelineNode.h"

namespace sfm::algorithm
{
    class FeatureExtractor;
	class ImageLoader;
}

namespace sfm::pipeline
{
    class FeatureExtractionNode
        : public PipelineNode
    {
    public:

        explicit FeatureExtractionNode(algorithm::ImageLoader& imageLoader, algorithm::FeatureExtractor& extractor);

        void Execute(PipelineContext& context) override;

    private:

        algorithm::ImageLoader& imageLoader_;
        algorithm::FeatureExtractor& extractor_;
    };
}