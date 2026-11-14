#pragma once

#include "Types.h"

namespace sfm::data
{
    struct Pose // switch to cv::Mat, init with "zero pose"
    {        
        cv::Mat R = cv::Mat::eye(3, 3, CV_64FC1);        
        cv::Mat t = cv::Mat::zeros(3, 1, CV_64FC1);
        bool locked = false;
    };

    struct View
    {
        // why so many ids? may be of use with later graph shenanigans. for now it looks like those will always store the same id
        ViewId id{};
        ImageId imageId{};
        CameraId cameraId{};

        bool registered{ false };

        Pose pose{};
    };
}