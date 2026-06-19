#pragma once

namespace sfm::pipeline
{
    class PipelineContext;

    class PipelineNode
    {
    public:

        virtual ~PipelineNode() = default;

        virtual void Execute(
            PipelineContext& context) = 0;
    };
}