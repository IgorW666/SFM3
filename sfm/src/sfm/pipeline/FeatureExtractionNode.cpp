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
    
    // a tiny bit faster then non omp. jpegs dont make a difference but pngs do
    void FeatureExtractionNode::Execute(PipelineContext& context)
    {
        auto& project = context.Project();

        algorithm::ImageLoadingParams loadingParams;
        loadingParams.convertToGray = true;

        std::vector<std::string> imgPaths;
        std::vector<sfm::data::ImageId> imgIds;

        for (const auto& [id, image] : project.images)
        {
            imgPaths.push_back(image.path);
            imgIds.push_back(id);
        }

        std::vector<cv::Mat> imgs = imageLoader_.Load(imgPaths, loadingParams); // this version uses openMP

        for (const auto& [id, image] : project.images)
        {            
            cv::Mat img;

            { // this "search" is probably not necessary, images should be in the correct order but it makes sure nothing goes wrong
                int idx = -1; // -1 so it throws VSOOR if something goes wrong
                for (int i = 0; i < imgIds.size();i++) {
                    if (imgIds[i] == id) idx = i;
                }
                if (idx == -1) std::cout << "FeatureExtractionNode::Execute openMP version encountered search problem\n"; // xD
                img = imgs[idx];
            }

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
            // somehow this is required even though there is a preload that reads image size somewhere upstream...
            project.images[id].width = img.cols;
            project.images[id].height = img.rows;
        }
    }
    
    // older version. works fine but doesnt use openMP for image loading
    /*void FeatureExtractionNode::Execute(PipelineContext& context)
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
            // somehow this is required even though there is a preload that reads image data somewhere...
			project.images[id].width = img.cols;
			project.images[id].height = img.rows;
        }
    }*/
}