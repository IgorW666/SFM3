#pragma once

#include <sfm/data/Landmark.h>
#include <sfm/project/Project.h>

#include <Eigen/Core>

namespace sfm::algorithm
{
    /// Retriangulates a landmark using all of its observations across multiple views.
    /// Uses SVD-based linear triangulation (DLT method) with robust validity checks.
    ///
    /// @param lm The landmark to retriangulate (will update xyz coordinates and reconstructed flag)
    /// @param project The project containing camera calibrations and view poses
    /// @return true if triangulation succeeded and point is valid, false otherwise
    bool retriangulateLandmark(sfm::data::Landmark& lm, sfm::project::Project& project);

    namespace triangulation_detail
    {
        /// Configuration for triangulation validity checks
        struct TriangulationConfig
        {
            double minDepth = 0.1;                    // Minimum valid depth from camera
            double maxDepth = 1000.0;                 // Maximum valid depth from camera
            double maxReprojectionError = 4.0;        // Maximum pixel reprojection error
            double minTriangulationAngle = 1.0;       // Minimum angle between rays (degrees)
        };

        /// Checks if a 3D point is in front of a camera (positive depth in camera frame)
        ///
        /// @param point3d The 3D point in world coordinates
        /// @param viewPose The camera pose (world to camera transformation)
        /// @param minDepth Minimum acceptable depth
        /// @param maxDepth Maximum acceptable depth
        /// @return true if point is in valid depth range in front of camera
        bool isPointInFrontOfCamera(
            const Eigen::Vector3d& point3d,
            const sfm::data::Pose& viewPose,
            double minDepth,
            double maxDepth);

        /// Computes the reprojection error of a 3D point in an image
        ///
        /// @param point3d The 3D point in world coordinates
        /// @param observation The observation (feature location)
        /// @param viewId The view where the observation occurs
        /// @param project The project
        /// @return Reprojection error in pixels, or -1.0 if computation failed
        double computeReprojectionError(
            const Eigen::Vector3d& point3d,
            const sfm::data::Observation& observation,
            const sfm::project::Project& project);

        /// Computes the angle between projection rays from two views to the same point
        ///
        /// @param point3d The 3D point in world coordinates
        /// @param viewId1 First view ID
        /// @param viewId2 Second view ID
        /// @param project The project
        /// @return Angle in degrees, or -1.0 if computation failed
        double computeTriangulationAngle(
            const Eigen::Vector3d& point3d,
            sfm::data::ViewId viewId1,
            sfm::data::ViewId viewId2,
            const sfm::project::Project& project);

        /// Validates a triangulated point against geometric constraints
        ///
        /// @param point3d The 3D point to validate
        /// @param observations The observations for this landmark
        /// @param project The project
        /// @param config Configuration parameters for validation
        /// @return true if point passes all validity checks
        bool isValidTriangulatedPoint(
            const Eigen::Vector3d& point3d,
            const std::vector<sfm::data::Observation>& observations,
            const sfm::project::Project& project,
            const TriangulationConfig& config);
    }
}