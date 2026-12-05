#pragma once

#include "PipelineNode.h"

namespace sfm::algorithm
{
    class FeatureExtractor;
	class ImageLoader;
    class SaliencyThresholdMaker;
}

namespace sfm::pipeline
{
    class FeatureExtractionNode
        : public PipelineNode
    {
    public:

        explicit FeatureExtractionNode(
            algorithm::ImageLoader& imageLoader,
            algorithm::FeatureExtractor& extractor,
            algorithm::SaliencyThresholdMaker& thresholdMaker);

        void Execute(PipelineContext& context) override;

    private:

        algorithm::ImageLoader& imageLoader_;
        algorithm::FeatureExtractor& extractor_;
        algorithm::SaliencyThresholdMaker& thresholdMaker_;
    };
}