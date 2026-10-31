#pragma once

#include "Types.h"

namespace sfm::data
{
    struct Pose // switch to cv::Mat
    {
        //double rotation[4]{};
        //double translation[3]{};
        cv::Mat R = cv::Mat::eye(3, 3, CV_64FC1);
        cv::Mat t = cv::Mat_<double>(3, 1, CV_64FC1);
    };

    struct View
    {
        ViewId id{};

        ImageId imageId{};
        CameraId cameraId{};

        bool registered{ false };

        Pose pose{};
    };
}