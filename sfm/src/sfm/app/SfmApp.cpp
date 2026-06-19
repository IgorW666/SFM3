#include "stdafx.h"

#include <sfm/app/SfmApp.h>

void sfm::app::SfMApp::ImportImages(const std::string& directory)
{
    // Implementation for importing images
}

const sfm::project::Project& sfm::app::SfMApp::Project() const
{
    return m_context.Project();
}
