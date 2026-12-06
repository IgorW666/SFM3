#pragma once

#include <sfm/algorithm/IBundleAdjustment.h>

namespace sfm::algorithm
{
    struct PreciseReprojectionError
    {
        PreciseReprojectionError(double observed_x, double observed_y)
            : observed_x(observed_x),
            observed_y(observed_y)
        {
        }

        template <typename T>
        bool operator()(const T* const camera,
            const T* const point,
            T* residuals) const
        {
            // camera matrix
            const T focal_x = camera[0];
            const T focal_y = camera[1];
            const T principal_x = camera[2];
            const T principal_y = camera[3];

            // pose: rotation vector followed by translation vector
            T p[3];
            ceres::AngleAxisRotatePoint(camera + 4, point, p);

            p[0] += camera[7];
            p[1] += camera[8];
            p[2] += camera[9];

            // perspective projection
            const T x = p[0] / p[2];
            const T y = p[1] / p[2];

            // distortion coefficients: k1, k2, p1, p2, k3
            const T k1 = camera[10];
            const T k2 = camera[11];
            const T p1 = camera[12];
            const T p2 = camera[13];
            const T k3 = camera[14];

            const T radius_squared = x * x + y * y;
            const T radial_distortion =
                T(1.0) +
                k1 * radius_squared +
                k2 * radius_squared * radius_squared +
                k3 * radius_squared * radius_squared * radius_squared;

            const T distorted_x =
                x * radial_distortion +
                T(2.0) * p1 * x * y +
                p2 * (radius_squared + T(2.0) * x * x);

            const T distorted_y =
                y * radial_distortion +
                p1 * (radius_squared + T(2.0) * y * y) +
                T(2.0) * p2 * x * y;

            // reprojection residuals
            const T predicted_x = focal_x * distorted_x + principal_x;
            const T predicted_y = focal_y * distorted_y + principal_y;

            residuals[0] = predicted_x - T(observed_x);
            residuals[1] = predicted_y - T(observed_y);

            return true;
        }

        static ceres::CostFunction* Create(
            double observed_x,
            double observed_y)
        {
            return new ceres::AutoDiffCostFunction<
                PreciseReprojectionError, 2, 15, 3>(
                    new PreciseReprojectionError(
                        observed_x, observed_y));
        }

        double observed_x;
        double observed_y;
    };

    // add reguralizations for:
    // 1. fx~fy
    // 2. cx/cy towards the image center
    // 3. distortion towards 0

    struct FocalLengthRegularization
    {
        explicit FocalLengthRegularization(double weight)
            : weight(weight)
        {
        }

        template <typename T>
        bool operator()(const T* const camera, T* residuals) const
        {
            residuals[0] =
                T(weight) * (camera[0] - camera[1]);

            return true;
        }

        static ceres::CostFunction* Create(double weight)
        {
            return new ceres::AutoDiffCostFunction<
                FocalLengthRegularization, 1, 15>(
                    new FocalLengthRegularization(weight));
        }

        double weight;
    };

    struct PrincipalPointRegularization
    {
        PrincipalPointRegularization(
            double center_x,
            double center_y,
            double weight)
            : center_x(center_x),
            center_y(center_y),
            weight(weight)
        {
        }

        template <typename T>
        bool operator()(const T* const camera, T* residuals) const
        {
            residuals[0] =
                T(weight) * (camera[2] - T(center_x));

            residuals[1] =
                T(weight) * (camera[3] - T(center_y));

            return true;
        }

        static ceres::CostFunction* Create(
            double center_x,
            double center_y,
            double weight)
        {
            return new ceres::AutoDiffCostFunction<
                PrincipalPointRegularization, 2, 15>(
                    new PrincipalPointRegularization(
                        center_x,
                        center_y,
                        weight));
        }

        double center_x;
        double center_y;
        double weight;
    };

    struct DistortionRegularization
    {
        explicit DistortionRegularization(double weight)
            : weight(weight)
        {
        }

        template <typename T>
        bool operator()(const T* const camera, T* residuals) const
        {
            for (int i = 0; i < 5; ++i) {
                residuals[i] =
                    T(weight) * camera[10 + i];
            }

            return true;
        }

        static ceres::CostFunction* Create(double weight)
        {
            return new ceres::AutoDiffCostFunction<
                DistortionRegularization, 5, 15>(
                    new DistortionRegularization(weight));
        }

        double weight;
    };

    class PreciseBundleAdjustment : public IBundleAdjustment
    {
    public:
        //virtual ~SimpleBundleAdjustment() = default;
        double Run(const BundleAdjustmentParams& params, sfm::project::Project& project) override;
    };
}