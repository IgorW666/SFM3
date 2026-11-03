#pragma once

#include "PipelineNode.h"
#include <sfm/pipeline/graph/ViewGraph.h>
#include <sfm/algorithm/FeatureMatcher.h>

//namespace sfm::algorithm
//{    
	//class FeatureMatcher; // non existing class
//}

namespace sfm::pipeline
{
    class SparseReconstructionNode
        : public PipelineNode
    {
    public:

        explicit SparseReconstructionNode(algorithm::FeatureMatcher& matcher);

        void Execute(PipelineContext& context) override;

    private:

		algorithm::FeatureMatcher& matcher_; // non existing class
		ViewGraph viewGraph_;
    };
}
