#pragma once

#include <unordered_map>

#include <sfm/data/Image.h>
#include <sfm/data/SaliencyImage.h>
#include <sfm/data/FeatureSet.h>
#include <sfm/data/Camera.h>
#include <sfm/data/View.h>
#include <sfm/data/Landmark.h>

namespace sfm::project
{
    struct Project
    {
        std::unordered_map<data::ImageId, data::Image> images;
        std::unordered_map<data::ImageId, data::SaliencyImage> saliencyImages;
        std::unordered_map<data::ImageId, data::FeatureSet> features;
        std::unordered_map<data::CameraId, data::Camera> cameras;
        std::unordered_map<data::ViewId, data::View> views;
        std::unordered_map<data::LandmarkId, data::Landmark> landmarks;            
    };
}