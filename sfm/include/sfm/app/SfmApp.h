#pragma once

#include <string>

#include <sfm/pipeline/PipelineContext.h> // also brings in sfm/project/Project.h

namespace sfm::app {

    class SfMApp
    {
    public:

        SfMApp();

        void ImportImages(const std::string& directory);

        const sfm::project::Project& Project() const;

    private:

        sfm::project::Project m_project; // SfmApp owns Project, PipelineContext references it
        sfm::pipeline::PipelineContext m_context;
    };

}