#pragma once

#include <QObject>
#include <sfm/pipeline/PipelineContext.h>
#include <filesystem>

namespace sfm::app {

    // worker object that executes pipeline operations off the main thread
    // lives on a QThread and communicates back via signals
    class PipelineWorker : public QObject
    {
        Q_OBJECT

    public:
        explicit PipelineWorker(sfm::pipeline::PipelineContext& context);

    public slots:
        void DoImportImages(const std::vector<std::filesystem::path>& imagePaths);
        void DoExtractFeatures(int featDensity, int maxFeats);
        void DoSparseReconstruction();
        void DoGenerateImageMasksAsync(int method);

    signals:
        void OperationFinished(const QString& operationName);
        void OperationFailed(const QString& operationName, const QString& error);
        void ProgressUpdated(int progress);

    private:
        sfm::pipeline::PipelineContext& m_context;
    };

}