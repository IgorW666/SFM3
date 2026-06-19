#include "stdafx.h"

#include <sfm/app/SfmApp.h>
#include <sfm/pipeline/PipelineContext.h> // needed to construct m_context

sfm::app::SfMApp::SfMApp()
    : m_project()
    , m_context(m_project) // initialize PipelineContext with the owned Project
{
}

void sfm::app::SfMApp::ImportImages(const std::string& directory)
{
    // Implementation for importing images
}

const sfm::project::Project& sfm::app::SfMApp::Project() const
{
    return m_context.Project();
}
