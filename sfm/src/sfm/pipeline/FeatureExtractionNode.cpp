//#include "stdafx.h"

#include <sfm/pipeline/FeatureExtractionNode.h>
#include <sfm/pipeline/PipelineContext.h>
#include <sfm/project/Project.h>
#include <sfm/algorithm/FeatureExtractor.h>
#include <sfm/algorithm/ImageLoader.h>

#include <iostream>


namespace sfm::pipeline
{

    FeatureExtractionNode::FeatureExtractionNode(algorithm::ImageLoader& imageLoader, algorithm::FeatureExtractor& extractor) :
        imageLoader_(imageLoader),
        extractor_(extractor)
    {
    }

    // for openMP repack id/image into std::vector and iterate with a regular for loop with #pragma omp parallel for schedule dynamic
    // if openCV extractors have ocl version load the images with openMP and extract with ocl in a separate loop
    void FeatureExtractionNode::Execute(PipelineContext& context)
    {
        auto& project = context.Project();

        algorithm::ImageLoadingParams loadingParams;
        loadingParams.convertToGray = true;

        for (const auto& [id, image] : project.images)
        {
            cv::Mat img = imageLoader_.Load(image.path, loadingParams);

            if (img.empty())
            {                
                std::cout << "Warning !!! FeatureExtractionNode::Execute Loaded image is empty: " << image.path << "\n";
                continue;
            }

            project.features[id] = extractor_.Extract(img);
            project.features.at(id).imgId = id;

			// make sure this really belongs here, maybe it should be in LoadImagesNode
			project.images[id].width = img.cols;
			project.images[id].height = img.rows;
        }
    }
}


















/*namespace sfm::pipeline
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
}*/