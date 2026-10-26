#pragma once

#include "PipelineNode.h"
#include <sfm/pipeline/graph/ViewGraph.h>

#include <filesystem>

namespace sfm::pipeline
{
    class ImageMatchingNode : public PipelineNode
    {
    public:

        explicit ImageMatchingNode(std::vector<std::filesystem::path> imagePaths);
        void Execute(PipelineContext& context) override;

    private:

        //..

		ViewGraph m_viewGraph;
    };
}