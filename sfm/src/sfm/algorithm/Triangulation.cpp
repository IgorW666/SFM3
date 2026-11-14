//#include "stdafx.h"

#include <sfm/algorithm/Triangulation.h>
#include <sfm/data/View.h>
#include <sfm/data/Camera.h>

#include <Eigen/Core>
#include <Eigen/SVD>

#include <opencv2/core/mat.hpp>
#include <cmath>

namespace sfm::algorithm
{
    namespace
    {
        constexpr double EPSILON = 1e-10;
        constexpr double DEG_TO_RAD = 3.14159265359 / 180.0;

        /// Converts a cv::Mat to an Eigen::Matrix3d
        Eigen::Matrix3d cvMatToEigen3d(const cv::Mat& mat)
        {
            Eigen::Matrix3d eigen;
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    eigen(i, j) = mat.at<double>(i, j);
                }
            }
            return eigen;
        }

        /// Converts a cv::Mat (3x1) to an Eigen::Vector3d
        Eigen::Vector3d cvMatToEigenVec3d(const cv::Mat& mat)
        {
            return Eigen::Vector3d(
                mat.at<double>(0, 0),
                mat.at<double>(1, 0),
                mat.at<double>(2, 0)
            );
        }

        /// Solves the linear system for triangulation using SVD
        Eigen::Vector3d triangulatePointSVD(
            const std::vector<Eigen::Vector2d>& points2d,
            const std::vector<Eigen::Matrix<double, 3, 4>>& projectionMatrices)
        {
            // Build the matrix A for the linear triangulation problem
            // Each observation contributes 2 equations: A*X = 0
            Eigen::MatrixXd A(points2d.size() * 2, 4);

            for (size_t i = 0; i < points2d.size(); ++i)
            {
                const double x = points2d[i](0);
                const double y = points2d[i](1);
                const auto& P = projectionMatrices[i];

                // First equation: x * P[2,:] - P[0,:] = 0
                A.row(i * 2) = x * P.row(2) - P.row(0);

                // Second equation: y * P[2,:] - P[1,:] = 0
                A.row(i * 2 + 1) = y * P.row(2) - P.row(1);
            }

            // Solve using SVD: find the eigenvector corresponding to smallest singular value
            Eigen::JacobiSVD<Eigen::MatrixXd> svd(A, Eigen::ComputeFullV);
            Eigen::Vector4d solution = svd.matrixV().col(3); // Last column (smallest singular value)

            // Convert from homogeneous to 3D coordinates
            Eigen::Vector3d point3d;
            if (std::abs(solution(3)) > EPSILON)
            {
                point3d = solution.head<3>() / solution(3);
            }
            else
            {
                point3d = solution.head<3>();
            }

            return point3d;
        }
    }

    namespace triangulation_detail
    {
        bool isPointInFrontOfCamera(
            const Eigen::Vector3d& point3d,
            const sfm::data::Pose& viewPose,
            double minDepth,
            double maxDepth)
        {
            try
            {
                // Transform point to camera coordinate frame: p_cam = R * (p_world - C)
                // where C = -R^T * t
                Eigen::Matrix3d R = cvMatToEigen3d(viewPose.R);
                Eigen::Vector3d t = cvMatToEigenVec3d(viewPose.t);

                // Point in camera frame
                Eigen::Vector3d point_cam = R * point3d + t;

                // Check if point is in front of camera (positive Z)
                double depth = point_cam(2);
                return depth >= minDepth && depth <= maxDepth;
            }
            catch (const std::exception&)
            {
                return false;
            }
        }

        double computeReprojectionError(
            const Eigen::Vector3d& point3d,
            const sfm::data::Observation& observation,
            const sfm::project::Project& project)
        {
            try
            {
                // Get view and camera
                auto viewIt = project.views.find(observation.viewId);
                if (viewIt == project.views.end()) return -1.0;

                auto cameraIt = project.cameras.find(viewIt->second.cameraId);
                if (cameraIt == project.cameras.end()) return -1.0;

                auto featureSetIt = project.features.find(observation.viewId);
                if (featureSetIt == project.features.end()) return -1.0;

                if (observation.featureId >= featureSetIt->second.keypoints.size()) return -1.0;

                // Get the observed 2D point
                const auto& keypoint = featureSetIt->second.keypoints[observation.featureId];
                Eigen::Vector2d observed(keypoint.pt.x, keypoint.pt.y);

                // Project 3D point to image
                Eigen::Matrix3d K = cvMatToEigen3d(cameraIt->second.K);
                Eigen::Matrix3d R = cvMatToEigen3d(viewIt->second.pose.R);
                Eigen::Vector3d t = cvMatToEigenVec3d(viewIt->second.pose.t);

                // p_cam = R * p_world + t
                Eigen::Vector3d point_cam = R * point3d + t;

                // Check if point is behind camera
                if (point_cam(2) <= EPSILON) return -1.0;

                // p_img = K * p_cam (in homogeneous coordinates)
                Eigen::Vector3d point_img_homo = K * point_cam;
                Eigen::Vector2d projected(
                    point_img_homo(0) / point_img_homo(2),
                    point_img_homo(1) / point_img_homo(2)
                );

                // Compute Euclidean distance in image space
                return (projected - observed).norm();
            }
            catch (const std::exception&)
            {
                return -1.0;
            }
        }

        double computeTriangulationAngle(
            const Eigen::Vector3d& point3d,
            sfm::data::ViewId viewId1,
            sfm::data::ViewId viewId2,
            const sfm::project::Project& project)
        {
            try
            {
                auto view1It = project.views.find(viewId1);
                auto view2It = project.views.find(viewId2);

                if (view1It == project.views.end() || view2It == project.views.end())
                    return -1.0;

                // Get camera centers from pose: C = -R^T * t
                Eigen::Matrix3d R1 = cvMatToEigen3d(view1It->second.pose.R);
                Eigen::Vector3d t1 = cvMatToEigenVec3d(view1It->second.pose.t);
                Eigen::Vector3d C1 = -R1.transpose() * t1;

                Eigen::Matrix3d R2 = cvMatToEigen3d(view2It->second.pose.R);
                Eigen::Vector3d t2 = cvMatToEigenVec3d(view2It->second.pose.t);
                Eigen::Vector3d C2 = -R2.transpose() * t2;

                // Rays from camera centers to point
                Eigen::Vector3d ray1 = (point3d - C1).normalized();
                Eigen::Vector3d ray2 = (point3d - C2).normalized();

                // Angle between rays
                double cosAngle = ray1.dot(ray2);
                // Clamp to [-1, 1] to avoid numerical issues in acos
                cosAngle = std::max(-1.0, std::min(1.0, cosAngle));
                double angleRad = std::acos(cosAngle);
                double angleDeg = angleRad / DEG_TO_RAD;

                return angleDeg;
            }
            catch (const std::exception&)
            {
                return -1.0;
            }
        }

        bool isValidTriangulatedPoint(
            const Eigen::Vector3d& point3d,
            const std::vector<sfm::data::Observation>& observations,
            const sfm::project::Project& project,
            const TriangulationConfig& config)
        {
            // Check for NaN or infinity
            if (!point3d.allFinite())
                return false;

            // Check cheirality: point must be in front of all cameras
            for (const auto& obs : observations)
            {
                auto viewIt = project.views.find(obs.viewId);
                if (viewIt == project.views.end()) return false;

                if (!isPointInFrontOfCamera(point3d, viewIt->second.pose, config.minDepth, config.maxDepth))
                    return false;
            }

            // Check reprojection error for all observations
            double totalReprojError = 0.0;
            int validReprojections = 0;

            for (const auto& obs : observations)
            {
                double error = computeReprojectionError(point3d, obs, project);
                if (error < 0.0) return false;  // Computation failed
                if (error > config.maxReprojectionError) return false;  // Error too large

                totalReprojError += error;
                validReprojections++;
            }

            // Check triangulation angle (only if we have at least 2 views)
            if (observations.size() >= 2)
            {
                double angle = computeTriangulationAngle(
                    point3d,
                    observations[0].viewId,
                    observations[1].viewId,
                    project
                );

                if (angle < 0.0) return false;  // Computation failed
                if (angle < config.minTriangulationAngle) return false;  // Angle too small
            }

            return true;
        }
    }

    bool retriangulateLandmark(sfm::data::Landmark& lm, sfm::project::Project& project)
    {
        // Need at least 2 observations for triangulation
        if (lm.observations.size() < 2)
        {
            lm.reconstructed = false;
            return false;
        }

        try
        {
            std::vector<Eigen::Vector2d> points2d;
            std::vector<Eigen::Matrix<double, 3, 4>> projectionMatrices;

            // Gather all observations and build projection matrices
            for (const auto& obs : lm.observations)
            {
                // Get the view and camera for this observation
                auto viewIt = project.views.find(obs.viewId);
                if (viewIt == project.views.end()) continue;

                auto cameraIt = project.cameras.find(viewIt->second.cameraId);
                if (cameraIt == project.cameras.end()) continue;

                auto featureSetIt = project.features.find(obs.viewId);
                if (featureSetIt == project.features.end()) continue;

                // Get the 2D feature point
                if (obs.featureId >= featureSetIt->second.keypoints.size()) continue;

                const auto& keypoint = featureSetIt->second.keypoints[obs.featureId];
                points2d.push_back(Eigen::Vector2d(keypoint.pt.x, keypoint.pt.y));

                // Build projection matrix P = K[R|t]
                Eigen::Matrix3d K = cvMatToEigen3d(cameraIt->second.K);
                Eigen::Matrix3d R = cvMatToEigen3d(viewIt->second.pose.R);
                Eigen::Vector3d t = cvMatToEigenVec3d(viewIt->second.pose.t);

                Eigen::Matrix<double, 3, 4> P;
                P.block<3, 3>(0, 0) = K * R;
                P.block<3, 1>(0, 3) = K * t;

                projectionMatrices.push_back(P);
            }

            if (points2d.size() < 2)
            {
                lm.reconstructed = false;
                return false;
            }

            // Solve triangulation
            Eigen::Vector3d triangulatedPoint = triangulatePointSVD(points2d, projectionMatrices);

            // Validate the triangulated point
            triangulation_detail::TriangulationConfig config;
            if (!triangulation_detail::isValidTriangulatedPoint(
                triangulatedPoint,
                lm.observations,
                project,
                config))
            {
                lm.reconstructed = false;
                return false;
            }

            // Update landmark
            lm.xyz[0] = triangulatedPoint(0);
            lm.xyz[1] = triangulatedPoint(1);
            lm.xyz[2] = triangulatedPoint(2);
            lm.reconstructed = true;
            return true;
        }
        catch (const std::exception&)
        {
            lm.reconstructed = false;
            return false;
        }
    }
}