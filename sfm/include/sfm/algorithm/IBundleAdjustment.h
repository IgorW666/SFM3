#pragma once

#pragma warning(disable : 4996)
#define GLOG_USE_GLOG_EXPORT

#include <glog/logging.h>

#include <ceres/cost_function.h>
#include <ceres/autodiff_cost_function.h>
#include <ceres/rotation.h>

#include <sfm/project/Project.h>

namespace sfm::algorithm
{
    struct BundleAdjustmentParams {
        int maxIters;
        double stopRMS;
    };

    class IBundleAdjustment
    {
    public:
        virtual ~IBundleAdjustment() = default;
        virtual double Run(const BundleAdjustmentParams& params, sfm::project::Project& project) = 0;    
    };
}