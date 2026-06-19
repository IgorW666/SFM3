#pragma once

#include "PipelineNode.h"

#include <filesystem>

namespace sfm::pipeline
{
    class LoadImagesNode : public PipelineNode
    {
    public:

        explicit LoadImagesNode(
            std::filesystem::path imageDirectory);

        void Execute(
            PipelineContext& context) override;

    private:

        std::filesystem::path imageDirectory_;
    };
}