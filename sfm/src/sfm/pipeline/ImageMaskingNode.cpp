//#include "stdafx.h"

#include <sfm/pipeline/ImageMaskingNode.h>
#include <sfm/pipeline/PipelineContext.h>
#include <sfm/project/Project.h>
#include <sfm/algorithm/IImageMasker.h>
#include <sfm/algorithm/ImageLoader.h>
#include <sfm/algorithm/Timer.h>

#include <iostream>

constexpr int miniatureImageLargerSide = 1024; // constant for QTLoader scale calculation

namespace sfm::pipeline
{

    ImageMaskingNode::ImageMaskingNode(algorithm::IImageMasker& imageMasker, algorithm::ImageLoader& imgLoader) :
        imgMasker_(imageMasker),
        imgLoader_(imgLoader)
    {
    }

//#pragma optimize("",off)
    void ImageMaskingNode::Execute(PipelineContext& context)
    {
        Timer t("ImageMaskingNode");

        auto& project = context.Project();

        algorithm::ImageMaskingParams maskingParams;

        // load images with QTLoader in a scaled version        
        for (const auto& [id, image] : project.images)
        {
            algorithm::ImageLoadingParams loadingParams; // images can be different so the scale may vary

            // u2net takes 320x320 blobs
            double scale = 1.0;

            {
                int largerSide = std::max(image.height, image.width);

                scale = double(miniatureImageLargerSide) / double(largerSide);

                loadingParams.scaleFactor = static_cast<float>(scale);

                bool await1 = 1;
            }

            cv::Mat img = imgLoader_.Load(image.path, loadingParams);

            if (img.empty())
            {                
                std::cout << "Warning !!! ImageMaskingNode::Execute Loaded image is empty: " << image.path << "\n";
                continue;
            }

            cv::Mat saliency = imgMasker_.Mask(img, maskingParams);

            project.saliencyImages[id].saliency = saliency;
            project.saliencyImages.at(id).imgId = id;
            project.saliencyImages.at(id).parentImgHeight = image.height;
            project.saliencyImages.at(id).parentImgWidth = image.width;
        }
        //bool wait = 0;
    }
//#pragma optimize("",on)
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