#include "stdafx.h"

#include <sfm/app/SfmApp.h>
#include <sfm/pipeline/PipelineContext.h> // needed to construct m_context
#include <sfm/pipeline/LoadImagesNode.h> // needed for ImportImages implementation

sfm::app::SfMApp::SfMApp() : 
    m_project()
    , m_context(m_project) // initialize PipelineContext with the owned Project
{
}

const sfm::project::Project& sfm::app::SfMApp::Project() const
{
    //return m_context.Project();
	return m_project; // return the owned Project directly
}

void sfm::app::SfMApp::ImportImages(const std::string& directory)
{
    m_project.images.clear();
    m_project.features.clear();
    m_project.cameras.clear();
    m_project.views.clear();
    m_project.landmarks.clear();

    pipeline::LoadImagesNode node(directory);
    node.Execute(m_context);
}