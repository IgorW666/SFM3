#pragma once

#include "PipelineNode.h"

namespace sfm::algorithm
{    
	class IImageMasker;
    class ImageLoader;
}

namespace sfm::pipeline
{
    class ImageMaskingNode : public PipelineNode
    {
    public:

        explicit ImageMaskingNode(algorithm::IImageMasker& imageMasker, algorithm::ImageLoader& imgLoader);

        void Execute(PipelineContext& context) override;

    private:

        algorithm::IImageMasker& imgMasker_;        
        algorithm::ImageLoader& imgLoader_;

    };
}