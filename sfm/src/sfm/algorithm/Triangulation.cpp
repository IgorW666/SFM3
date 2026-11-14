//#include "stdafx.h"

#include <sfm/algorithm/Triangulation.h>
#include <sfm/data/View.h>
#include <sfm/data/Camera.h>

#include <Eigen/Core>
#include <Eigen/SVD>

#include <opencv2/core/mat.hpp>

namespace sfm::algorithm
{
    namespace
    {        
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

        Eigen::Vector3d cvMatToEigenVec3d(const cv::Mat& mat)
        {
            return Eigen::Vector3d(
                mat.at<double>(0, 0),
                mat.at<double>(1, 0),
                mat.at<double>(2, 0)
            );
        }

        // solves the linear system for triangulation using SVD
        Eigen::Vector3d triangulatePointSVD(
            const std::vector<Eigen::Vector2d>& points2d,
            const std::vector<Eigen::Matrix<double, 3, 4>>& projectionMatrices)
        {
            // build the matrix A for the linear triangulation problem
            // each observation contributes 2 equations: A*X = 0
            Eigen::MatrixXd A(points2d.size() * 2, 4);

            for (size_t i = 0; i < points2d.size(); ++i)
            {
                const double x = points2d[i](0);
                const double y = points2d[i](1);
                const auto& P = projectionMatrices[i];

                // first equation: x * P[2,:] - P[0,:] = 0
                A.row(i * 2) = x * P.row(2) - P.row(0);

                // second equation: y * P[2,:] - P[1,:] = 0
                A.row(i * 2 + 1) = y * P.row(2) - P.row(1);
            }

            // solve using SVD: find the eigenvector of A^T*A corresponding to smallest eigenvalue
            Eigen::JacobiSVD<Eigen::MatrixXd> svd(A, Eigen::ComputeFullV);
            Eigen::Vector4d solution = svd.matrixV().col(3); // last column (smallest singular value)

            // convert from homogeneous to 3D coordinates
            Eigen::Vector3d point3d;
            if (std::abs(solution(3)) > 1e-10)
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

    void retriangulateLandmark(sfm::data::Landmark& lm, sfm::project::Project& project)
    {
        // need at least 2 observations for triangulation
        if (lm.observations.size() < 2)
        {
            lm.reconstructed = false;
            return;
        }

        try
        {
            std::vector<Eigen::Vector2d> points2d;
            std::vector<Eigen::Matrix<double, 3, 4>> projectionMatrices;

            // gather all observations and build projection matrices
            for (const auto& obs : lm.observations)
            {
                // get the view and camera for this observation
                auto viewIt = project.views.find(obs.viewId);
                if (viewIt == project.views.end()) continue;

                auto cameraIt = project.cameras.find(viewIt->second.cameraId);
                if (cameraIt == project.cameras.end()) continue;

                auto featureSetIt = project.features.find(obs.viewId);
                if (featureSetIt == project.features.end()) continue;

                // get the 2D feature point
                if (obs.featureId >= featureSetIt->second.keypoints.size()) continue;

                const auto& keypoint = featureSetIt->second.keypoints[obs.featureId];
                points2d.push_back(Eigen::Vector2d(keypoint.pt.x, keypoint.pt.y));

                // build projection matrix P = K[R|t]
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
                return;
            }

            // solve
            Eigen::Vector3d triangulatedPoint = triangulatePointSVD(points2d, projectionMatrices);

            // update landmark
            lm.xyz[0] = triangulatedPoint(0);
            lm.xyz[1] = triangulatedPoint(1);
            lm.xyz[2] = triangulatedPoint(2);
            lm.reconstructed = true;
        }
        catch (const std::exception&)
        {
            lm.reconstructed = false;
        }
    }
}