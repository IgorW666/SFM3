#pragma once

// after switching to QTCore and thread worker I need some kind of a progress/tick callback from nodes

namespace sfm::pipeline
{
    class PipelineContext;
    class PipelineNode
    {
    public:
        virtual ~PipelineNode() = default;
        virtual void Execute(PipelineContext& context) = 0;
    };
}