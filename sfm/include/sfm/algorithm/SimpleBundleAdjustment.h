#pragma once

#include <sfm/algorithm/IBundleAdjustment.h>

namespace sfm::algorithm
{
    struct SimpleReprojectionError
    {
        SimpleReprojectionError(double observed_x, double observed_y,
            double cx, double cy)
            : observed_x(observed_x),
            observed_y(observed_y),
            cx(cx),
            cy(cy)
        {
        }

        template <typename T>
        bool operator()(const T* const camera,
            const T* const point,
            T* residuals) const
        {
            // rotation
            T p[3];
            ceres::AngleAxisRotatePoint(camera, point, p);

            // translation
            p[0] += camera[3];
            p[1] += camera[4];
            p[2] += camera[5];

            // perspective projection
            const T xp = p[0] / p[2];
            const T yp = p[1] / p[2];

            // intrinsics (fx = fy)
            const T focal = camera[6];

            const T predicted_x = focal * xp + T(cx);
            const T predicted_y = focal * yp + T(cy);

            // reprojection residuals
            residuals[0] = predicted_x - T(observed_x);
            residuals[1] = predicted_y - T(observed_y);

            return true;
        }

        static ceres::CostFunction* Create(
            double observed_x,
            double observed_y,
            double cx,
            double cy)
        {
            return new ceres::AutoDiffCostFunction<
                SimpleReprojectionError, 2, 7, 3>(
                    new SimpleReprojectionError(
                        observed_x, observed_y, cx, cy));
        }

        double observed_x;
        double observed_y;
        double cx;
        double cy;
    };


    struct SimpleReprojectionErrorCF // constant F(ocal)
    {
        SimpleReprojectionErrorCF(double observed_x, double observed_y,
            double cx, double cy)
            : observed_x(observed_x),
            observed_y(observed_y),
            cx(cx),
            cy(cy)
        {
        }

        template <typename T>
        bool operator()(const T* const camera,
            const T* const f,
            const T* const point,
            T* residuals) const
        {
            // Rotation
            T p[3];
            ceres::AngleAxisRotatePoint(camera, point, p);

            // Translation
            p[0] += camera[3];
            p[1] += camera[4];
            p[2] += camera[5];

            // Perspective projection
            const T xp = p[0] / p[2];
            const T yp = p[1] / p[2];

            // Projection using shared focal length
            const T predicted_x = f[0] * xp + T(cx);
            const T predicted_y = f[0] * yp + T(cy);

            // Reprojection residuals
            residuals[0] = predicted_x - T(observed_x);
            residuals[1] = predicted_y - T(observed_y);

            return true;
        }

        static ceres::CostFunction* Create(
            double observed_x,
            double observed_y,
            double cx,
            double cy)
        {
            return new ceres::AutoDiffCostFunction<
                SimpleReprojectionErrorCF, 2, 6, 1, 3>(
                    new SimpleReprojectionErrorCF(
                        observed_x, observed_y, cx, cy));
        }

        double observed_x;
        double observed_y;
        double cx;
        double cy;
    };




    class SimpleBundleAdjustment : public IBundleAdjustment
    {
    public:
        //virtual ~SimpleBundleAdjustment() = default;
        double Run(const BundleAdjustmentParams& params, sfm::project::Project& project) override;
    };
}