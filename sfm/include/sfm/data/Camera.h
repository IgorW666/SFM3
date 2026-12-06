#pragma once

#include "Types.h"

namespace sfm::data
{
    struct Camera 
    {
        CameraId id{};

        //double fx{};
        //double fy{};

        //double cx{};
        //double cy{};

        cv::Mat K = cv::Mat::eye(3, 3, CV_64FC1);
        cv::Mat distCoeffs = cv::Mat_<double>(5, 1, CV_64FC1); // k1 k2 p1 p2 k3
    };
}