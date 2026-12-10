#include <iostream>

#include <sfm/algorithm/SiftFeatureExtractor.h>
#include <sfm/algorithm/Timer.h>

#include <opencv2/features2d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#if HAVE_CUDA
#include <popsift/popsift.h>
#include <popsift/features.h>
#include <popsift/common/device_prop.h>
#endif


namespace sfm::algorithm
{
#if HAVE_CUDA
    static PopsiftTransform loadImgForPopsift(std::string imgPth)
    {
        const int maxWidth = 4096;
        const int maxHeight = 2610;

        cv::Mat img = cv::imread(imgPth, cv::IMREAD_GRAYSCALE);

        PopsiftTransform t;

        if (img.empty())
        {
            std::cout << "Failed to load image: " << imgPth << std::endl;
        }

        t.originalWidth = img.cols;
        t.originalHeight = img.rows;

        if (img.channels() == 3)
            cv::cvtColor(img, img, cv::COLOR_BGR2GRAY);
        else if (img.channels() == 4)
            cv::cvtColor(img, img, cv::COLOR_BGRA2GRAY);

        if (img.rows > img.cols)
        {
            cv::rotate(img, img, cv::ROTATE_90_CLOCKWISE);
            t.rotatedCW = true;
        }

        double scaleX = static_cast<double>(maxWidth) / img.cols;
        double scaleY = static_cast<double>(maxHeight) / img.rows;
        t.scale = std::min({ scaleX, scaleY, 1.0 });

        if (t.scale < 1.0)
        {
            cv::resize(img, img, cv::Size(), t.scale, t.scale, cv::INTER_AREA);
        }

        t.img = img;

        return t;
    }

    static PopsiftTransform prepareImageForPopsift(const cv::Mat& input)
    {
        const int maxWidth = 4096;
        const int maxHeight = 2610;

        PopsiftTransform t;

        if (input.empty())
            return t;

        cv::Mat img = input.clone();

        t.originalWidth = img.cols;
        t.originalHeight = img.rows;

        switch (img.channels())
        {
        case 3:
            cv::cvtColor(img, img, cv::COLOR_BGR2GRAY);
            break;

        case 4:
            cv::cvtColor(img, img, cv::COLOR_BGRA2GRAY);
            break;

        default:
            break;
        }

        if (img.rows > img.cols)
        {
            cv::rotate(img, img, cv::ROTATE_90_CLOCKWISE);
            t.rotatedCW = true;
        }

        const double scaleX = double(maxWidth) / img.cols;
        const double scaleY = double(maxHeight) / img.rows;

        t.scale = std::min({ scaleX, scaleY, 1.0 });

        if (t.scale < 1.0)
        {
            cv::resize(
                img,
                img,
                cv::Size(),
                t.scale,
                t.scale,
                cv::INTER_AREA);
        }

        t.img = std::move(img);

        return t;
    }

    static void configurePopSift(popsift::Config& config, FeatureDensity density)
    {
        config.setSigma(1.6f);
        config.setFilterGridSize(4);
        config.setFilterSorting(popsift::Config::LargestScaleFirst);

        switch (density)
        {
        case FeatureDensity::LO:
            config.setOctaves(3);
            config.setLevels(3);
            config.setThreshold(0.06f);
            config.setEdgeLimit(10.0f);
            config.setFilterMaxExtrema(5000);
            break;

        case FeatureDensity::MID:
            config.setOctaves(4);
            config.setLevels(3);
            config.setThreshold(0.04f);
            config.setEdgeLimit(12.0f);
            config.setFilterMaxExtrema(15000);
            break;

        case FeatureDensity::HI:
            config.setOctaves(5);
            config.setLevels(4);
            config.setThreshold(0.02f);
            config.setEdgeLimit(15.0f);
            config.setFilterMaxExtrema(50000);
            break;

        case FeatureDensity::DEF:
        default:
            break;
        }
    }

    static void restoreKeypoints(std::vector<cv::KeyPoint>& kps, const PopsiftTransform& t)
    {
        if (t.scale <= 0.0)
            return;

        const float invScale = static_cast<float>(1.0 / t.scale);

        for (auto& kp : kps)
        {
            kp.pt *= invScale;
            kp.size *= invScale;

            if (t.rotatedCW)
            {
                float x = kp.pt.x;
                kp.pt.x = static_cast<float>(t.originalWidth) - kp.pt.y;
                kp.pt.y = x;
                kp.angle = std::fmod(kp.angle + 90.0f, 360.0f);
            }
        }
    }

    data::FeatureSet SiftFeatureExtractor::Extract(const cv::Mat& image)
    {
        data::FeatureSet result;

        popsift::Config config;
        config.setVerbose(1);

        config.setMode(popsift::Config::PopSift);
        config.setNormMode(popsift::Config::RootSift);

        FeatureDensity density = FeatureDensity::DEF;

        configurePopSift(config, density);

        PopSift sift(
            config,
            popsift::Config::ExtractingMode,
            PopSift::ByteImages
        );

        PopsiftTransform t = prepareImageForPopsift(image);

        PopSift::AllocTest test = sift.testTextureFit(t.img.cols, t.img.rows);

        if (test == 0) {
            std::cout << "Image dimensions are supported by CUDA texture engine.\n";
        }

        const cv::Mat& imgGray = t.img;

        if (imgGray.empty()) {
            std::cerr << "Input image is empty.\n";
        }

        cv::Mat src = imgGray;

        if (src.type() != CV_8U)
            src.convertTo(src, CV_8U);

        if (!src.isContinuous())
            src = src.clone();

        SiftJob* job = sift.enqueue(src.cols, src.rows, src.data);
        if (!job)
            throw std::runtime_error("PopSift enqueue failed");

        popsift::Features* features = job->get();

        std::vector<cv::KeyPoint> cv_kps;
        cv::Mat cv_desc;

        int total_desc = features->getDescriptorCount();

        if (total_desc > 0)
        {
            cv_kps.reserve(total_desc);
            cv_desc.create(total_desc, 128, CV_32F);

            int row = 0;
            for (const popsift::Feature& f : *features)
            {
                for (int i = 0; i < f.num_ori; ++i)
                {
                    cv::KeyPoint kp;
                    kp.pt.x = f.xpos;
                    kp.pt.y = f.ypos;
                    kp.size = f.sigma * 2.0f;
                    kp.angle = f.orientation[i] * 180.0f / float(CV_PI);

                    const popsift::Descriptor* d = f.desc[i];
                    if (d)
                    {
                        float* dst = cv_desc.ptr<float>(row);
                        std::memcpy(dst, d->features, 128 * sizeof(float));

                        float sumSq = 0.0f;
                        for (int k = 0; k < 128; ++k) {
                            float v = dst[k];
                            sumSq += v * v;
                        }
                        float l2 = std::sqrt(sumSq);
                        float resp = l2;
                        kp.response = resp;
                    }

                    cv_kps.push_back(kp);
                    ++row;
                }
            }
        }

        delete features;
        delete job;

        result.keypoints = std::move(cv_kps);
        result.descriptors = std::move(cv_desc);

        std::cout << "Found "
            << result.keypoints.size()
            << " PopSift keypoints.\n";

        std::cout << "Restoring keypoint coordinates to original image space...\n";

        restoreKeypoints(result.keypoints, t);

        sift.uninit();

        return result;
    }
    
#else
    // https://www.robots.ox.ac.uk/~vgg/publications/2013/arandjelovic13b/arandjelovic13b.pdf
    void convertToRootSIFT(cv::Mat& descriptors)
    {
        constexpr float eps = 1e-7f;    
        for (int i = 0; i < descriptors.rows; ++i)
        {
            float* desc = descriptors.ptr<float>(i);    
            float sum = 0.0f;
            for (int j = 0; j < descriptors.cols; ++j) sum += desc[j];    
            const float invSum = 1.0f / (sum + eps);    
            for (int j = 0; j < descriptors.cols; ++j) desc[j] = std::sqrt(desc[j] * invSum);
        }
    }      

    data::FeatureSet SiftFeatureExtractor::Extract(const cv::Mat& image, const cv::Mat& mask)
    {
        Timer t("");
        data::FeatureSet result;
        cv::Ptr<cv::SIFT> sift;

        switch (params_.density) {
        case FeatureDensity::LO:            
            sift = cv::SIFT::create(0, 3, 0.08, 14, 2.4, true); // very low
            break;

        case FeatureDensity::MID:
            sift = cv::SIFT::create(0, 3, 0.01, 10, 1.6, true); // norm
            break;

        case FeatureDensity::HI:
            sift = cv::SIFT::create(0, 3, 0.01, 12, 1.6, true); // high            
            break;

        case FeatureDensity::DEF:
            sift = cv::SIFT::create();
            break;

        default:
            sift = cv::SIFT::create();
            break;
        }

        if (params_.maxFeats > 0) sift->setNFeatures(params_.maxFeats); // << this only takes response into account

        sift->detectAndCompute(
            image,
            mask.empty() ? cv::noArray() : mask, // triple check !!!
            result.keypoints,
            result.descriptors);

        std::cout << "SiftFeatureExtractor extracted: " << result.keypoints.size() << " features. ";

        if (convertToRootSift_) {
            convertToRootSIFT(result.descriptors);
        }

        return result;
    }

    std::vector<data::FeatureSet> SiftFeatureExtractor::Extract(const std::vector<cv::Mat>& images, const std::vector<cv::Mat>& masks)
    {
        // so it turns out detectAndCompute uses mutithreading inside so it makes no sene to parallelize it
        std::cout << "SiftFeatureExtractor::Extract openMP version not implemented";
        return std::vector<data::FeatureSet>();
    }

    void SiftFeatureExtractor::setConvertToRootSift(bool val)
    {
        convertToRootSift_ = val;
    }
#endif

}

// older version with manual feature limiter (size * response)
/*data::FeatureSet SiftFeatureExtractor::Extract(const cv::Mat& image, const cv::Mat& mask)
    {
        Timer t("");

        data::FeatureSet result;

        //cv::Ptr<cv::SIFT> sift = cv::SIFT::create(0, 3, 0.01, 12, 1.6, true); // high
        //cv::Ptr<cv::SIFT> sift = cv::SIFT::create(0, 3, 0.01, 10, 1.6, true); // norm
        //cv::Ptr<cv::SIFT> sift = cv::SIFT::create(0, 3, 0.04, 12, 2.0, true); // low
        //cv::Ptr<cv::SIFT> sift = cv::SIFT::create(0, 3, 0.08, 14, 2.4, true); // very low

        cv::Ptr<cv::SIFT> sift;

        switch (params_.density) {
        case FeatureDensity::LO:
            //sift = cv::SIFT::create(0, 3, 0.04, 12, 2.0, true); // low
            sift = cv::SIFT::create(0, 3, 0.08, 14, 2.4, true); // very low
            break;

        case FeatureDensity::MID:
            sift = cv::SIFT::create(0, 3, 0.01, 10, 1.6, true); // norm
            break;

        case FeatureDensity::HI:
            sift = cv::SIFT::create(0, 3, 0.01, 12, 1.6, true); // high
            //sift = cv::SIFT::create(0, 3, 0.0075, 16, 1.4, true); // v. high
            break;

        case FeatureDensity::DEF:
            sift = cv::SIFT::create();
            break;

        default:
            sift = cv::SIFT::create();
            break;
        }

        if (params_.maxFeats > 0) sift->setNFeatures(params_.maxFeats); // << this only takes response into account

        sift->detectAndCompute(
            image,
            mask.empty() ? cv::noArray() : mask, // triple check !!!
            result.keypoints,
            result.descriptors);

        std::cout << "SiftFeatureExtractor extracted: " << result.keypoints.size() << " features. ";

        // feature limiter: score = size * response, keep top N
        //if (params_.maxFeats > 0 && static_cast<int>(result.keypoints.size()) > params_.maxFeats)
        //{
        //    // Create index-score pairs
        //    std::vector<std::pair<int, float>> indexScores;
        //    indexScores.reserve(result.keypoints.size());
        //
        //    for (size_t i = 0; i < result.keypoints.size(); ++i)
        //    {
        //        float score = result.keypoints[i].size * result.keypoints[i].response;
        //          indexScores.push_back({ static_cast<int>(i), score });
        //    }
        //
        //    // sort by score in descending order
        //    std::sort(
        //        indexScores.begin(),
        //        indexScores.end(),
        //        [](const std::pair<int, float>& a, const std::pair<int, float>& b)
        //        { return a.second > b.second; });
        //
        //    std::vector<cv::KeyPoint> filteredKeypoints;
        //    filteredKeypoints.reserve(params_.maxFeats);
        //
        //    cv::Mat filteredDescriptors(params_.maxFeats, result.descriptors.cols, result.descriptors.type());
        //
        //    for (int i = 0; i < params_.maxFeats; ++i)
        //    {
        //        int origIdx = indexScores[i].first;
        //        filteredKeypoints.push_back(result.keypoints[origIdx]);
        //
        //        result.descriptors.row(origIdx).copyTo(filteredDescriptors.row(i));
        //    }
        //
        //    result.keypoints = std::move(filteredKeypoints);
        //    result.descriptors = std::move(filteredDescriptors);
        //
        //    std::cout << "Limited to " << params_.maxFeats << " keypoints.  "; // no new line because of the timer
        //}

        if (convertToRootSift_) {
            convertToRootSIFT(result.descriptors);
        }

        return result;
    }*/