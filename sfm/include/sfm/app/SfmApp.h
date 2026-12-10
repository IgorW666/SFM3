#pragma once

#include <string>
#include <filesystem>
#include <memory>
#include <QObject>
#include <QThread>

#include <sfm/pipeline/PipelineContext.h> // also brings in sfm/project/Project.h

namespace sfm::app {

    class PipelineWorker;

    class SfMApplication : public QObject
    {
        Q_OBJECT

    public:
        explicit SfMApplication(QObject* parent = nullptr);
        ~SfMApplication();

    public: // "controller" methods, called by the GUI (synchronous, for backward compatibility)
        void ImportImages(const std::vector<std::filesystem::path>& imagePaths);
        void ExtractFeatures(int featDensity, int maxFeats = -1);
        void MatchImages(); // probably deprecated/MFD
        void SparseReconstruction(); // changing tabs to "Sparse Reconstruction"

    public: // asynchronous versions (non-blocking)
        void ImportImagesAsync(const std::vector<std::filesystem::path>& imagePaths);
        void ExtractFeaturesAsync(int featDensity, int maxFeats = -1);
        void SparseReconstructionAsync();
        void GenerateImageMasksAsync(int method);

    public: // the rest
        /*const*/ sfm::project::Project& Project() /*const*/;

    signals:
        void OperationFinished(const QString& operationName);
        void OperationFailed(const QString& operationName, const QString& error);
        void ProgressUpdated(int progress);

    private:
        sfm::project::Project m_project; // SfmApp owns Project, PipelineContext references it
        sfm::pipeline::PipelineContext m_context;

        // threading infrastructure
        std::unique_ptr<QThread> m_workerThread;
        PipelineWorker* m_worker; // owned by m_workerThread
    };

}