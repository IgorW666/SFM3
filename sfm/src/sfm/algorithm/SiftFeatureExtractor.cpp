#pragma once

#include "stdafx.h"

#include <sfm/algorithm/SiftFeatureExtractor.h>

#include <opencv2/features2d.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <popsift/popsift.h>
#include <popsift/features.h>
#include <popsift/common/device_prop.h> // popsift::cuda::reset()

//#include <intrin.h> // << <immintrin.h> <xmmintrin.h>

namespace sfm::algorithm
{

    static PopsiftTransform loadImgForPopsift(std::string imgPth) // mfd?
    {
        const int maxWidth = 4096;
        const int maxHeight = 2610;

        cv::Mat img = cv::imread(imgPth, cv::IMREAD_GRAYSCALE); // z kodu ponizej wynika ze popsift pracuje na obrazach 1-kanalowych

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

        switch (img.channels()) // raczej mfd ale niech sobie bedzie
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
        // Common sensible defaults
        config.setSigma(1.6f);                     // SIFT standard
        config.setFilterGridSize(4);               // split image into 4x4 tiles for grid filtering
        config.setFilterSorting(popsift::Config::LargestScaleFirst); // stable selection

        // Values chosen to be analogous to common SIFT/OpenCV contrast/edge settings:
        // - OpenCV SIFT contrastThreshold default = 0.04
        // - Edge threshold typical = 10..16
        // For PopSift the meaning is the same (peak / edge filtering) so we pick:
        // LO  -> fewer, stronger features (higher contrast threshold)
        // MID -> default, balanced
        // HI  -> many features (lower threshold)
        switch (density)
        {
        case FeatureDensity::LO:
            config.setOctaves(3);
            config.setLevels(3);
            config.setThreshold(0.06f);         // stronger filtering -> fewer keypoints
            config.setEdgeLimit(10.0f);         // stricter edge suppression
            config.setFilterMaxExtrema(5000);   // cap descriptors returned
            break;

        case FeatureDensity::MID:
            config.setOctaves(4);
            config.setLevels(3);
            config.setThreshold(0.04f);         // typical SIFT contrast threshold
            config.setEdgeLimit(12.0f);         // moderate edge filtering
            config.setFilterMaxExtrema(15000);  // balanced cap
            break;

        case FeatureDensity::HI:
            config.setOctaves(5);
            config.setLevels(4);
            config.setThreshold(0.02f);         // lower threshold -> more keypoints
            config.setEdgeLimit(15.0f);         // allow slightly more edge responses
            config.setFilterMaxExtrema(50000);  // large cap for dense extraction
            break;

        case FeatureDensity::DEF:
        default:
            // Leave PopSift defaults (do not override) so behavior matches library defaults.
            // If you want explicit defaults, uncomment and tune the lines below.
            // config.setOctaves(4);
            // config.setLevels(3);
            // config.setThreshold(0.04f);
            // config.setEdgeLimit(12.0f);
            // config.setFilterMaxExtrema(15000);
            break;
        }
    }

    static void restoreKeypoints(std::vector<cv::KeyPoint>& kps, const PopsiftTransform& t)
    {
        if (t.scale <= 0.0)
            return;

        const float invScale = static_cast<float>(1.0 / t.scale);

        // dwie petle
        /*
        if (t.rotatedCW)
        {
            for (auto& kp : kps)
            {
                kp.pt *= invScale;
                kp.size *= invScale;

                float x = kp.pt.x;
                kp.pt.x = static_cast<float>(t.originalWidth) - kp.pt.y;
                kp.pt.y = x;
                kp.angle = std::fmod(kp.angle + 90.0f, 360.0f);
            }
        }
        else
        {
            for (auto& kp : kps)
            {
                kp.pt *= invScale;
                kp.size *= invScale;
            }
        }
        */

        // jedna petla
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


    data::FeatureSet SiftFeatureExtractor::Extract(
        const cv::Mat& image)
    {
        data::FeatureSet result;

        popsift::Config config;
        config.setVerbose(1);

        config.setMode(popsift::Config::PopSift); // PopSift, OpenCV, VLFeat, Def = PopSift       
        config.setNormMode(popsift::Config::RootSift); // RootSift, Classic    

        //config.setFilterGridSize(popsift::Config::);

		FeatureDensity density = FeatureDensity::DEF; // or LO, HI, DEF

        configurePopSift(config, density);

        PopSift sift(
            config,
            popsift::Config::ExtractingMode,
            PopSift::ByteImages
        );

        //auto imgs = transformImgsForPopsift(data);

		//PopsiftTransform t = loadImgForPopsift(imagePath);

		PopsiftTransform t = prepareImageForPopsift(image);

        PopSift::AllocTest test = sift.testTextureFit(t.img.cols, t.img.rows);

        if (test == 0) { // wez to na odwrot napisz i return jesli sie nie miesci...
            std::cout << "Image dimensions are supported by CUDA texture engine.\n";
        }

        int avgKps = 0;

        const cv::Mat& imgGray = t.img;

        if (imgGray.empty()) {
            //std::cerr << "Image is empty or failed to load: " << imagePath << std::endl; 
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

                        // Option A: L2 norm response (default recommendation)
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

        //std::cout << "found " << result.keypoints.size() << " popsift keypoints in image[" << imagePath << "]\n";

        std::cout << "Found "
            << result.keypoints.size()
            << " PopSift keypoints.\n";

        std::cout << "Restoring keypoint coordinates to original image space...\n";

		restoreKeypoints(result.keypoints, t);

        // MASKI !!!
        
        //if (!data.nodeVec[n].mask.empty())
        //{
        //    maskKeypoints(data.nodeVec[n].keypoints, data.nodeVec[n].descriptors, data.nodeVec[n].mask);
        //}      
        
        sift.uninit();

        return result;
    }
}


/*data::FeatureSet SiftFeatureExtractor::Extract( // oryginalny STUB
    const std::string& imagePath)
{
    data::FeatureSet result;

    auto image =
        cv::imread(
            imagePath,
            cv::IMREAD_GRAYSCALE
        ); // cv::IMREAD_REDUCED_COLOR_2 4 8 - wczytywanie obrazów w mniejszej rozdzielczoœci

    auto sift =
        cv::SIFT::create();

    sift->detectAndCompute(
        image,
        cv::noArray(),
        result.keypoints,
        result.descriptors);

    return result;
}*/