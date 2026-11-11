#pragma once

#include <unordered_map>

#include "PipelineNode.h" // ?
#include <sfm/pipeline/graph/ViewGraph.h>
#include <sfm/algorithm/FeatureMatcher.h>
#include <sfm/data/Landmark.h>
#include <sfm/data/View.h>


namespace sfm::pipeline
{
    class SparseReconstructionNode
        : public PipelineNode
    {
    public:

        explicit SparseReconstructionNode(algorithm::FeatureMatcher& matcher);
        void Execute(PipelineContext& context) override;

    private:

		algorithm::FeatureMatcher& matcher_; 
		ViewGraph viewGraph_;

        // NO NO NO !!! views and landmarks are part of the project (context)
        //std::unordered_map<sfm::data::ViewId, sfm::data::View> views_;
        //std::unordered_map<sfm::data::LandmarkId, sfm::data::Landmark> landmarks_; 
    };
}
