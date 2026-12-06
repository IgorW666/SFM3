#include <QImageReader> // for width/height extraction without loading pixel data

#include <sfm/pipeline/LoadImagesNode.h>
#include <sfm/pipeline/PipelineContext.h>
#include <sfm/data/Image.h>

#include <filesystem>
#include <algorithm>
#include <string>

namespace fs = std::filesystem;

namespace sfm::pipeline
{
    LoadImagesNode::LoadImagesNode(std::vector<std::filesystem::path> imagePaths) :
        imagePaths_(std::move(imagePaths))
    {
    }

    static std::pair<int, int> getImgFileWidthHeight(std::filesystem::path path) {

        QString qPath(path.c_str());

        QImageReader reader(qPath);

        if (!reader.canRead())
            return {-1,-1};

        QSize size = reader.size();

        if (!size.isValid())
            return {-1,-1};

        int width = size.width();
        int height = size.height();

        return { width, height };
    }

    void LoadImagesNode::Execute(PipelineContext& context)
    {
        auto& project = context.Project();

        // start nextId after the highest existing id to avoid collisions
        data::ImageId nextId = 0;
        for (const auto& kv : project.images)
        {
            if (kv.first >= nextId) nextId = kv.first + 1;
        }

        // sort image paths in ascending order << affects reconstruction order
        {
            std::sort(imagePaths_.begin(), imagePaths_.end());
        }

        for (const auto& path : imagePaths_)
        {
            std::error_code ec;
            if (!fs::is_regular_file(path, ec))
            {
                continue;
            }            

            auto wh = getImgFileWidthHeight(path);

            data::Image image;
            image.id = nextId++;
            image.path = path.string();

            image.width = wh.first;
            image.height = wh.second;

            project.images.emplace(image.id, std::move(image));
        }
    }
} // namespace sfm::pipeline