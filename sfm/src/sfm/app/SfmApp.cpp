//#include "stdafx.h" // get rid of this ancient thing

#include <sfm/app/SfmApp.h>

#include <sfm/pipeline/PipelineContext.h> // needed to construct m_context
#include <sfm/pipeline/LoadImagesNode.h> // needed for ImportImages implementation
#include <sfm/pipeline/FeatureExtractionNode.h> // needed for ExtractFeatures implementation
#include <sfm/pipeline/SparseReconstructionNode.h>

#include <sfm/algorithm/ImageLoaderCV.h>
#include <sfm/algorithm/SiftFeatureExtractor.h>
//#include <sfm/algorithm/FeatureMatcher.h>
#include <sfm/algorithm/FeatureMatcherSIFTCpu.h>

sfm::app::SfMApplication::SfMApplication() :
    m_project()
    , m_context(m_project) // initialize PipelineContext with the owned Project
{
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

void sfm::app::SfMApplication::ExtractFeatures()
{
    auto extractor = algorithm::SiftFeatureExtractor(); // Create a SiftFeatureExtractor instance
    auto imageLoader = algorithm::ImageLoaderCV(); // Create an ImageLoader instance (using OpenCV)

    auto node = pipeline::FeatureExtractionNode(imageLoader, extractor); // Create a FeatureExtractor instance
    node.Execute(m_context);
}

void sfm::app::SfMApplication::MatchImages()
{
	//auto matcher = algorithm::BruteForceMatcher(); // Create a BruteForceMatcher instance
}

void sfm::app::SfMApplication::SparseReconstruction()
{
	sfm::algorithm::FeatureMatchingParams params;
    auto matcher = algorithm::FeatureMatcherSIFTCpu(params);
    auto node = pipeline::SparseReconstructionNode(matcher);    
    node.Execute(m_context);
	// only sequential alignment for now, no image matching
}
