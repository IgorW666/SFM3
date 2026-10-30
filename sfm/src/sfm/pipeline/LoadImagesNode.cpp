//#include "stdafx.h"

#include <sfm/pipeline/LoadImagesNode.h>
#include <sfm/pipeline/PipelineContext.h>
#include <sfm/data/Image.h>

#include <filesystem>
#include <algorithm>

namespace fs = std::filesystem;

namespace sfm::pipeline
{
    LoadImagesNode::LoadImagesNode(std::vector<std::filesystem::path> imagePaths) :
        imagePaths_(std::move(imagePaths))
    {
    }

    void LoadImagesNode::Execute(PipelineContext& context)
    {
        auto& project = context.Project();

        // Start nextId after the highest existing id to avoid collisions
        data::ImageId nextId = 0;
        for (const auto& kv : project.images)
        {
            if (kv.first >= nextId)
                nextId = kv.first + 1;
        }

        for (const auto& path : imagePaths_)
        {
            std::error_code ec;
            if (!fs::is_regular_file(path, ec))
            {
                continue;
            }

            data::Image image;
            image.id = nextId++;
            image.path = path.string();

            project.images.emplace(
                image.id,
                std::move(image));
        }
    }
} // namespace sfm::pipeline