#pragma once

#include <sfm/project/Project.h>

namespace sfm::pipeline
{
    class PipelineContext
    {
    public:

        explicit PipelineContext(
            project::Project& project);

        project::Project& Project()
        {
            return project_;
        }

        const project::Project& Project() const
        {
            return project_;
        }

    private:

        project::Project& project_; // PipelineContext references Project, SfmApp owns project !!!
    };
}