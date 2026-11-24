#pragma once

#include <string>
#include <filesystem>
#include <sfm/pipeline/PipelineContext.h> // also brings in sfm/project/Project.h

namespace sfm::app {

    class SfMApplication
    {
    public:

        SfMApplication();

	public: // "controller" methods, called by the GUI
        void ImportImages(const std::vector<std::filesystem::path>& imagePaths);
		void ExtractFeatures(int featDensity, int maxFeats = -1);
		void MatchImages(); // probably deprecated
		void SparseReconstruction(); // changing tabs to "Sparse Reconstruction"

    public: // the rest
        const sfm::project::Project& Project() const;

    private:
        sfm::project::Project m_project; // SfmApp owns Project, PipelineContext references it
        sfm::pipeline::PipelineContext m_context;
    };

}