#include "stdafx.h"

//#include "../../../../sfm/include/sfm/pipeline/FeatureExtractionNode.h"
//#include "../../../../sfm/include/sfm/pipeline/PipelineContext.h"
//#include "../../../../sfm/include/sfm/project/Project.h"
//#include "../../../../sfm/include/sfm/pipeline/FeatureExtractor.h"

#include <sfm/pipeline/FeatureExtractionNode.h>
#include <sfm/pipeline/PipelineContext.h>
#include <sfm/project/Project.h>
#include <sfm/algorithm/FeatureExtractor.h>

namespace sfm::pipeline
{
    FeatureExtractionNode::FeatureExtractionNode(algorithm::FeatureExtractor& extractor) :
        extractor_(extractor)
    {
    }

    void FeatureExtractionNode::Execute(
        PipelineContext& context)
    {
        auto& project =
            context.Project();

        for (const auto& [id, image]
            : project.images)
        {
            auto features =
                extractor_.Extract(
                    image.path);

            project.features[id] =
                std::move(features);
        }
    }
}