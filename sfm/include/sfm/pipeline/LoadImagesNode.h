#pragma once

#include "PipelineNode.h"

#include <filesystem>

namespace sfm::pipeline
{
    class LoadImagesNode : public PipelineNode
    {
    public:

        explicit LoadImagesNode(std::vector<std::filesystem::path> imagePaths);

        void Execute(PipelineContext& context) override;        
            

    private:

        std::vector<std::filesystem::path> imagePaths_;
    };
}