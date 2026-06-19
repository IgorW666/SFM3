#include "stdafx.h"

#include "../../../include/sfm/pipeline/LoadImagesNode.h"

#include <filesystem>

#include "../../../include/sfm/pipeline/PipelineContext.h"
#include "../../../include/sfm/data/Image.h"

namespace fs = std::filesystem;

namespace sfm::pipeline
{
    LoadImagesNode::LoadImagesNode(
        fs::path imageDirectory)
        :
        imageDirectory_(std::move(imageDirectory))
    {
    }

    void LoadImagesNode::Execute(
        PipelineContext& context)
    {
        auto& project =
            context.Project();

        data::ImageId nextId = 0;

        for (const auto& entry :
            fs::directory_iterator(imageDirectory_))
        {
            if (!entry.is_regular_file())
            {
                continue;
            }

            data::Image image;

            image.id = nextId++;
            image.path = entry.path().string();

            project.images.emplace(
                image.id,
                std::move(image));
        }
    }
}