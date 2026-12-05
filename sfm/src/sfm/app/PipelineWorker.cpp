#include <sfm/app/PipelineWorker.h>

#include <sfm/pipeline/LoadImagesNode.h>
#include <sfm/pipeline/FeatureExtractionNode.h>
#include <sfm/pipeline/SparseReconstructionNode.h>
#include <sfm/pipeline/ImageMaskingNode.h>

#include <sfm/algorithm/ImageLoaderCV.h>
#include <sfm/algorithm/ImageLoaderQT.h>
#include <sfm/algorithm/SiftFeatureExtractor.h>
#include <sfm/algorithm/FeatureMatcherSIFTCpu.h>
#include <sfm/algorithm/ImageMaskeru2Net.h>
#include <sfm/algorithm/SaliencyThresholdMaker.h>

#include <iostream>

namespace sfm::app {

    PipelineWorker::PipelineWorker(sfm::pipeline::PipelineContext& context)
        : m_context(context)
    {
    }

    void PipelineWorker::DoImportImages(const std::vector<std::filesystem::path>& imagePaths)
    {
        try
        {
            // it will reset for now
            auto& project = m_context.Project();
            const_cast<sfm::project::Project&>(project).images.clear();
            const_cast<sfm::project::Project&>(project).features.clear();
            const_cast<sfm::project::Project&>(project).cameras.clear();
            const_cast<sfm::project::Project&>(project).views.clear();
            const_cast<sfm::project::Project&>(project).landmarks.clear();

            sfm::pipeline::LoadImagesNode node(imagePaths);
            node.Execute(m_context);

            emit OperationFinished("ImportImages");
        }
        catch (const std::exception& e)
        {
            std::cerr << "ImportImages error: " << e.what() << '\n';
            emit OperationFailed("ImportImages", QString::fromStdString(e.what()));
        }
    }

    void PipelineWorker::DoExtractFeatures(int featDensity, int maxFeats)
    {
        try
        {
            algorithm::FeatureExtractorParams params;

            switch (featDensity) {
            case 0: params.density = algorithm::FeatureDensity::LO;
                break;

            case 1: params.density = algorithm::FeatureDensity::MID;
                break;

            case 2: params.density = algorithm::FeatureDensity::HI;
                break;

            case 3: params.density = algorithm::FeatureDensity::DEF;
                break;

            default: params.density = algorithm::FeatureDensity::DEF;
                break;
            }

            if (maxFeats > 0) params.maxFeats = maxFeats;

            auto extractor = algorithm::SiftFeatureExtractor(params);
            auto imageLoader = algorithm::ImageLoaderCV();
            auto threshMaker = algorithm::SaliencyThresholdMaker();

            auto node = sfm::pipeline::FeatureExtractionNode(imageLoader, extractor, threshMaker);
            node.Execute(m_context);            

            emit OperationFinished("ExtractFeatures");
        }
        catch (const std::exception& e)
        {
            std::cerr << "ExtractFeatures error: " << e.what() << '\n';
            emit OperationFailed("ExtractFeatures", QString::fromStdString(e.what()));
        }
    }

    void PipelineWorker::DoSparseReconstruction()
    {
        try
        {
            sfm::algorithm::FeatureMatchingParams params;
            auto matcher = algorithm::FeatureMatcherSIFTCpu(params);
            auto node = sfm::pipeline::SparseReconstructionNode(matcher);
            node.Execute(m_context);
            // only sequential alignment for now, no image matching
            emit OperationFinished("SparseReconstruction");
        }
        catch (const std::exception& e)
        {
            std::cerr << "SparseReconstruction error: " << e.what() << '\n';
            emit OperationFailed("SparseReconstruction", QString::fromStdString(e.what()));
        }
    }

    void PipelineWorker::DoGenerateImageMasksAsync(int method) {
        try {
            auto imageMasker = sfm::algorithm::ImageMaskerU2Net();
            auto imageLoader = sfm::algorithm::ImageLoaderQT();

            auto node = sfm::pipeline::ImageMaskingNode(imageMasker, imageLoader);
            node.Execute(m_context);            
            emit OperationFinished("GenerateImageMasks");
        }
        catch (const std::exception& e) {
            std::cerr << "GenerateImageMasks error: " << e.what() << '\n';
            emit OperationFailed("GenerateImageMasks", QString::fromStdString(e.what()));
        }
    }

}