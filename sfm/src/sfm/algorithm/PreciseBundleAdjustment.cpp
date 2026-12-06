#include <sfm/algorithm/PreciseBundleAdjustment.h>

#include <ceres/ceres.h>
#include <ceres/rotation.h>

#include <opencv2/opencv.hpp>

namespace
{
	using PreciseCameraMap =
		std::unordered_map<
		sfm::data::ViewId,
		std::array<double, 15>>;

	PreciseCameraMap getCams(const sfm::project::Project& project)
	{
		PreciseCameraMap cameras;

		for (const auto& [viewId, view] : project.views) {
			const auto& camera = project.cameras.at(view.cameraId);

			std::array<double, 15> cameraParameters{};

			cv::Mat rotationVector;
			cv::Rodrigues(view.pose.R, rotationVector);

			// pose: rotation vector
			cameraParameters[4] = rotationVector.at<double>(0);
			cameraParameters[5] = rotationVector.at<double>(1);
			cameraParameters[6] = rotationVector.at<double>(2);

			// pose: translation vector
			cameraParameters[7] = view.pose.t.at<double>(0);
			cameraParameters[8] = view.pose.t.at<double>(1);
			cameraParameters[9] = view.pose.t.at<double>(2);

			// camera matrix
			cameraParameters[0] = camera.K.at<double>(0, 0); // fx
			cameraParameters[1] = camera.K.at<double>(1, 1); // fy
			cameraParameters[2] = camera.K.at<double>(0, 2); // cx
			cameraParameters[3] = camera.K.at<double>(1, 2); // cy

			// distortion coefficients: k1, k2, p1, p2, k3
			for (int i = 0; i < 5; ++i) {
				cameraParameters[10 + i] =
					camera.distCoeffs.at<double>(i, 0);
			}

			cameras.emplace(viewId, cameraParameters);
		}

		return cameras;
	}

	void setCams(
		const PreciseCameraMap& cameras,
		sfm::project::Project& project)
	{
		for (const auto& [viewId, cameraParameters] : cameras) {
			auto& view = project.views.at(viewId);
			auto& camera = project.cameras.at(view.cameraId);

			cv::Mat rotationVector(3, 1, CV_64F);
			rotationVector.at<double>(0) = cameraParameters[4];
			rotationVector.at<double>(1) = cameraParameters[5];
			rotationVector.at<double>(2) = cameraParameters[6];

			cv::Rodrigues(rotationVector, view.pose.R);

			view.pose.t.at<double>(0) = cameraParameters[7];
			view.pose.t.at<double>(1) = cameraParameters[8];
			view.pose.t.at<double>(2) = cameraParameters[9];

			camera.K.at<double>(0, 0) = cameraParameters[0]; // fx
			camera.K.at<double>(1, 1) = cameraParameters[1]; // fy
			camera.K.at<double>(0, 2) = cameraParameters[2]; // cx
			camera.K.at<double>(1, 2) = cameraParameters[3]; // cy

			for (int i = 0; i < 5; ++i) {
				camera.distCoeffs.at<double>(i, 0) =
					cameraParameters[10 + i];
			}
		}
	}
}

namespace sfm::algorithm
{        
    double PreciseBundleAdjustment::Run(
        const BundleAdjustmentParams& params,
        sfm::project::Project& project)
    {
        ceres::Problem problem;
        ceres::LossFunction* lossBA = new ceres::HuberLoss(4.0);

        PreciseCameraMap ceresCams = getCams(project);

        uint32_t dbgCtrUnregistered = 0;

        for (auto& [landmarkId, landmark] : project.landmarks) {
            if (!landmark.reconstructed) {
                continue;
            }

            if (landmark.observations.size() < 3) {
                continue;
            }

            for (const auto& observation : landmark.observations) {
                const auto viewId =
                    static_cast<sfm::data::ViewId>(observation.viewId);

                const auto& view = project.views.at(viewId);

                if (!view.registered) {
                    ++dbgCtrUnregistered;
                    continue;
                }

                const auto imageId =
                    static_cast<sfm::data::ImageId>(observation.viewId);

                const auto featureId =
                    static_cast<sfm::data::FeatureId>(observation.featureId);

                const auto& keypoint =
                    project.features.at(imageId)
                    .keypoints[static_cast<int>(featureId)];

                ceres::CostFunction* costFunction =
                    PreciseReprojectionError::Create(
                        keypoint.pt.x,
                        keypoint.pt.y);

                problem.AddResidualBlock(
                    costFunction,
                    lossBA,
                    ceresCams.at(viewId).data(),
                    landmark.xyz);
            }
        }

        /*for (const auto& [viewId, view] : project.views) {
            if (!view.registered) {
                continue;
            }

            if (view.pose.locked) {
                problem.SetParameterBlockConstant(
                    ceresCams.at(viewId).data());
            }
        }*/

        constexpr double focalLengthWeight = 1.0;
        constexpr double principalPointWeight = 1.0;
        constexpr double distortionWeight = 1.0;
        constexpr bool lockK3 = true;

        for (const auto& [viewId, view] : project.views) {
            if (!view.registered) {
                continue;
            }

            if (lockK3) {
                for (const auto& [viewId, view] : project.views) {
                    if (!view.registered) {
                        continue;
                    }

                    problem.SetManifold(
                        ceresCams.at(viewId).data(),
                        new ceres::SubsetManifold(
                            15,
                            std::vector<int>{ 14 }));
                }
            }

            const auto& image = project.images.at(view.imageId);

            const double imageCenterX =
                static_cast<double>(image.width) * 0.5;

            const double imageCenterY =
                static_cast<double>(image.height) * 0.5;

            problem.AddResidualBlock(
                FocalLengthRegularization::Create(
                    focalLengthWeight),
                nullptr,
                ceresCams.at(viewId).data());

            problem.AddResidualBlock(
                PrincipalPointRegularization::Create(
                    imageCenterX,
                    imageCenterY,
                    principalPointWeight),
                nullptr,
                ceresCams.at(viewId).data());

            problem.AddResidualBlock(
                DistortionRegularization::Create(
                    distortionWeight),
                nullptr,
                ceresCams.at(viewId).data());
        }

        ceres::Solver::Options options;
        options.minimizer_progress_to_stdout = true;
        options.max_num_iterations = params.maxIters;
        options.num_threads = std::thread::hardware_concurrency();

        ceres::Solver::Summary summary;
        ceres::Solve(options, &problem, &summary);

        setCams(ceresCams, project);

        if (dbgCtrUnregistered > 0) {
            std::cout
                << "\n\n\n\n WARNING !!! \n"
                << " unregistered view access in BA !!! \n"
                << " dbgCtrUnregistered: "
                << dbgCtrUnregistered
                << "\n\n\n\n";
        }

        return summary.final_cost;
    }

}