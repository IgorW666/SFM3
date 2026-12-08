//#include "stdafx.h"

#include <sfm/pipeline/FeatureExtractionNode.h>
#include <sfm/pipeline/PipelineContext.h>
#include <sfm/project/Project.h>
#include <sfm/algorithm/FeatureExtractor.h>
#include <sfm/algorithm/ImageLoader.h>
#include <sfm/algorithm/SaliencyThresholdMaker.h>

#include <iostream>


namespace sfm::pipeline
{

    FeatureExtractionNode::FeatureExtractionNode(
        algorithm::ImageLoader& imageLoader,
        algorithm::FeatureExtractor& extractor,
        algorithm::SaliencyThresholdMaker& thresholdMaker) :
        imageLoader_(imageLoader),
        extractor_(extractor),
        thresholdMaker_(thresholdMaker)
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

            cv::Mat maybeMask;

            {
                auto it = project.saliencyImages.find(id);

                if (!(it == project.saliencyImages.end())) {

                    auto& saliencyImage = project.saliencyImages.at(id);

                    if (!saliencyImage.saliency.empty()) { // double check !!!

                        cv::Mat saliency = project.saliencyImages.at(id).saliency;
                        sfm::algorithm::SaliencyThresholdParams stmParams;
                        stmParams.threshold = saliencyImage.threshold;                        
                        stmParams.parentImgHeight = img.rows;
                        stmParams.parentImgWidth = img.cols;
                        saliencyImage.parentImgHeight = img.rows;
                        saliencyImage.parentImgWidth = img.cols;
                        maybeMask = thresholdMaker_.Make(saliency, stmParams);
                        bool wait = 1;
                    }
                }
            }

            project.features[id] = extractor_.Extract(img, maybeMask);
            project.features.at(id).imgId = id;

			// make sure this really belongs here, maybe it should be in LoadImagesNode
			project.images[id].width = img.cols;
			project.images[id].height = img.rows;
        }
    }

    // supposedly openMP version but I have to think more about it
    /*void FeatureExtractionNode::Execute(PipelineContext& context)
    {
        auto& project = context.Project();

        algorithm::ImageLoadingParams loadingParams;
        loadingParams.convertToGray = true;

        std::vector<std::pair<sfm::data::ImageId, sfm::data::Image>> imagesVec;

        for (const auto& [id, image] : project.images) {
            imagesVec.push_back({id, image});
        }

        //for (const auto& [id, image] : project.images)
        for (int i=0;i<imagesVec.size(); i++)
        {
            sfm::data::ImageId id = imagesVec[i].first;
            sfm::data::Image image = imagesVec[i].second;

            cv::Mat img = imageLoader_.Load(image.path, loadingParams);

            if (img.empty())
            {
                std::cout << "Warning !!! FeatureExtractionNode::Execute Loaded image is empty: " << image.path << "\n";
                continue;
            }

            cv::Mat maybeMask;

            {
                auto it = project.saliencyImages.find(id);

                if (!(it == project.saliencyImages.end())) {

                    auto& saliencyImage = project.saliencyImages.at(id);

                    if (!saliencyImage.saliency.empty()) { // double check !!!

                        cv::Mat saliency = project.saliencyImages.at(id).saliency;
                        sfm::algorithm::SaliencyThresholdParams stmParams;
                        stmParams.threshold = saliencyImage.threshold;                        
                        stmParams.parentImgHeight = img.rows;
                        stmParams.parentImgWidth = img.cols;
                        saliencyImage.parentImgHeight = img.rows;
                        saliencyImage.parentImgWidth = img.cols;
                        maybeMask = thresholdMaker_.Make(saliency, stmParams);                        
                    }
                }
            }

            project.features[id] = extractor_.Extract(img, maybeMask);
            project.features.at(id).imgId = id;

            // make sure this really belongs here, maybe it should be in LoadImagesNode
            project.images[id].width = img.cols;
            project.images[id].height = img.rows;
        }
    }*/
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