#include <sfm/app/SfmApp.h>
#include <sfm/app/PipelineWorker.h>

#include <sfm/pipeline/PipelineContext.h> // needed to construct m_context
#include <sfm/pipeline/LoadImagesNode.h> // needed for ImportImages implementation
#include <sfm/pipeline/FeatureExtractionNode.h> // needed for ExtractFeatures implementation
#include <sfm/pipeline/SparseReconstructionNode.h>

#include <sfm/algorithm/ImageLoaderCV.h>
#include <sfm/algorithm/SiftFeatureExtractor.h>
#include <sfm/algorithm/FeatureMatcherSIFTCpu.h>
#include <sfm/algorithm/SaliencyThresholdMaker.h>

// check for openCL
#include <opencv2/core/ocl.hpp> // opencl
#include <iostream>             // ...

void checkOpenCL()
{
    //cv::ocl::setUseOpenCL(true);

    std::cout << "Have OpenCL: "
        << cv::ocl::haveOpenCL() << '\n';

    std::cout << "Use OpenCL: "
        << cv::ocl::useOpenCL() << '\n';

    if (cv::ocl::haveOpenCL())
    {
        cv::ocl::Context context;
        if (context.create(cv::ocl::Device::TYPE_GPU))
        {
            for (size_t i = 0; i < context.ndevices(); ++i)
            {
                cv::ocl::Device device = context.device(i);

                std::cout << "Device: " << device.name() << '\n';
                std::cout << "Vendor: " << device.vendorName() << '\n';
                std::cout << "Version: " << device.version() << '\n';
            }
        }
    }
    //std::cout << cv::getBuildInformation() << '\n';
}

namespace sfm::app {

    // "Controllers" ... sort of

    SfMApplication::SfMApplication(QObject* parent)
        : QObject(parent)
        , m_project()
        , m_context(m_project) // initialize PipelineContext with the owned Project
        , m_workerThread(std::make_unique<QThread>())
        , m_worker(nullptr)
    {
        checkOpenCL();

        // create and move worker to thread
        m_worker = new PipelineWorker(m_context);
        m_worker->moveToThread(m_workerThread.get());

        // connect worker signals to my signals for relay to GUI
        connect(m_worker, &PipelineWorker::OperationFinished, this, &SfMApplication::OperationFinished);
        connect(m_worker, &PipelineWorker::OperationFailed, this, &SfMApplication::OperationFailed);
        connect(m_worker, &PipelineWorker::ProgressUpdated, this, &SfMApplication::ProgressUpdated);

        // connect thread signals
        connect(m_workerThread.get(), &QThread::finished, m_worker, &QObject::deleteLater);

        m_workerThread->start();
    }

    SfMApplication::~SfMApplication()
    {
        // stop and wait for worker thread to finish
        if (m_workerThread && m_workerThread->isRunning())
        {
            m_workerThread->quit();
            m_workerThread->wait();
        }
    }

    /*const*/ sfm::project::Project& SfMApplication::Project() /*const*/
    {
        //return m_context.Project();    // NO !!!
        return m_project; // return the owned Project directly
    }

    // synchronous versions , probably MFD

    void SfMApplication::ImportImages(const std::vector<std::filesystem::path>& imagePaths)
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

    void SfMApplication::ExtractFeatures(int featDensity, int maxFeats)
    {

        //algorithm::SiftFeatureExtractorParams params; // was just FeatureExtractorParams
        algorithm::FeatureExtractorParams params;

        switch (featDensity) {
        case 0: params.density = algorithm::FeatureDensity::LO;
            break;

        case 1: params.density = algorithm::FeatureDensity::MID;
            break;

        case 2: params.density = algorithm::FeatureDensity::HI;
            break;

        case 3: params.density = algorithm::FeatureDensity::DEF;
            break;

        default: params.density = algorithm::FeatureDensity::DEF;
            break;
        }

        if (maxFeats > 0) params.maxFeats = maxFeats;

        auto extractor = algorithm::SiftFeatureExtractor(params);
        auto imageLoader = algorithm::ImageLoaderCV();
        auto threshMaker = algorithm::SaliencyThresholdMaker();

        auto node = pipeline::FeatureExtractionNode(imageLoader, extractor, threshMaker);
        node.Execute(m_context);
    }

    void SfMApplication::MatchImages()
    {
        // not implemented yet. probably MFD
    }

    void SfMApplication::SparseReconstruction()
    {
        sfm::algorithm::FeatureMatchingParams params;
        auto matcher = algorithm::FeatureMatcherSIFTCpu(params);
        auto node = pipeline::SparseReconstructionNode(matcher);
        node.Execute(m_context);
        // only sequential alignment for now, no image matching
    }

    // asynchronous versions (non-blocking, runs on worker thread)

    void SfMApplication::ImportImagesAsync(const std::vector<std::filesystem::path>& imagePaths)
    {
        QMetaObject::invokeMethod(m_worker, "DoImportImages",
            Qt::QueuedConnection,
            Q_ARG(std::vector<std::filesystem::path>, imagePaths));
    }

    void SfMApplication::ExtractFeaturesAsync(int featDensity, int maxFeats)
    {
        QMetaObject::invokeMethod(m_worker, "DoExtractFeatures",
            Qt::QueuedConnection,
            Q_ARG(int, featDensity),
            Q_ARG(int, maxFeats));
    }

    void SfMApplication::SparseReconstructionAsync()
    {
        QMetaObject::invokeMethod(m_worker, "DoSparseReconstruction",
            Qt::QueuedConnection);
    }

    void SfMApplication::GenerateImageMasksAsync(int method)
    {
        QMetaObject::invokeMethod(m_worker, "DoGenerateImageMasksAsync",
            Qt::QueuedConnection,
            Q_ARG(int, method) // maybe enums ?
        );
    }

}