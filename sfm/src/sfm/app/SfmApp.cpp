#include <sfm/app/SfmApp.h>

#include <sfm/pipeline/PipelineContext.h> // needed to construct m_context
#include <sfm/pipeline/LoadImagesNode.h> // needed for ImportImages implementation
#include <sfm/pipeline/FeatureExtractionNode.h> // needed for ExtractFeatures implementation
#include <sfm/pipeline/SparseReconstructionNode.h>

#include <sfm/algorithm/ImageLoaderCV.h>
#include <sfm/algorithm/SiftFeatureExtractor.h>
#include <sfm/algorithm/FeatureMatcherSIFTCpu.h>

// check for openCL
#include <opencv2/core/ocl.hpp> // opencl
#include <iostream>             // ...

void checkOpenCL()
{
    //cv::ocl::setUseOpenCL(true);

    std::cout << "Have OpenCL: "
        << cv::ocl::haveOpenCL() << '\n';

    std::cout << "Use OpenCL: "
        << cv::ocl::useOpenCL() << '\n';

    if (cv::ocl::haveOpenCL())
    {
        cv::ocl::Context context;
        if (context.create(cv::ocl::Device::TYPE_GPU))
        {
            for (size_t i = 0; i < context.ndevices(); ++i)
            {
                cv::ocl::Device device = context.device(i);

                std::cout << "Device: " << device.name() << '\n';
                std::cout << "Vendor: " << device.vendorName() << '\n';
                std::cout << "Version: " << device.version() << '\n';
            }
        }
    }
    //std::cout << cv::getBuildInformation() << '\n';
}



// "Controllers" ... sort of

sfm::app::SfMApplication::SfMApplication() :
    m_project()
    , m_context(m_project) // initialize PipelineContext with the owned Project
{    
    checkOpenCL();
}

const sfm::project::Project& sfm::app::SfMApplication::Project() const
{
    //return m_context.Project();    // NO !!!
	return m_project; // return the owned Project directly
}

void sfm::app::SfMApplication::ImportImages(const std::vector<std::filesystem::path>& imagePaths)
{
  // it will reset for now
    m_project.images.clear();
    m_project.features.clear();
    m_project.cameras.clear();
    m_project.views.clear();
    m_project.landmarks.clear();
    pipeline::LoadImagesNode node(imagePaths);
	node.Execute(m_context);
}

void sfm::app::SfMApplication::ExtractFeatures(int featDensity, int maxFeats)
{

    //algorithm::SiftFeatureExtractorParams params; // was just FeatureExtractorParams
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

    default : params.density = algorithm::FeatureDensity::DEF;
        break;
    }

    if (maxFeats > 0) params.maxFeats = maxFeats;

    auto extractor = algorithm::SiftFeatureExtractor(params);
    auto imageLoader = algorithm::ImageLoaderCV();

    auto node = pipeline::FeatureExtractionNode(imageLoader, extractor);
    node.Execute(m_context);
}

void sfm::app::SfMApplication::MatchImages()
{
	//auto matcher = algorithm::BruteForceMatcher();
}

void sfm::app::SfMApplication::SparseReconstruction()
{
	sfm::algorithm::FeatureMatchingParams params;
    auto matcher = algorithm::FeatureMatcherSIFTCpu(params);
    auto node = pipeline::SparseReconstructionNode(matcher);    
    node.Execute(m_context);
	// only sequential alignment for now, no image matching
}
