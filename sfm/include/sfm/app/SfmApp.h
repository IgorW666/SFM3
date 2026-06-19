#include <sfm/pipeline/PipelineContext.h>

namespace sfm::app {

    class SfMApp
    {
    public:

        void ImportImages(const std::string& directory);

        //void ExtractFeatures();

        const sfm::project::Project& Project() const;

    private:

        sfm::project::Project m_project; // SfmApp owns Project, PipelineContext references it !!!

        sfm::pipeline::PipelineContext m_context;
    };

}