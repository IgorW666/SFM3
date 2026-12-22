#include <sfm/algorithm/SimpleBundleAdjustment.h>

#include <ceres/ceres.h>
#include <ceres/rotation.h>

#include <opencv2/opencv.hpp>

namespace sfm::algorithm
{   
     /*
    double SimpleBundleAdjustment::Run(const BundleAdjustmentParams& params, sfm::project::Project& project)
    {
		ceres::Problem problem;
		ceres::LossFunction* lossBA = new ceres::HuberLoss(4.0);	
		
		// initial idea was to have a single K across whole reconstruction but images may be horizontal or vertical
		// hmm, fx/fy could be global but that requires a slightly different cost function with separate F
		std::unordered_map<sfm::data::ViewId, std::array<double, 7>> ceresCams;

		for (const auto& [vId, view] : project.views) {
			std::array<double, 7> camArr;

			cv::Mat rotVec;

			cv::Rodrigues(view.pose.R, rotVec);

			camArr[0] = rotVec.at<double>(0);
			camArr[1] = rotVec.at<double>(1);
			camArr[2] = rotVec.at<double>(2);

			//sfm::data::CameraId cId = static_cast<sfm::data::CameraId>(vId); // view stores cId...

			camArr[3] = view.pose.t.at<double>(0);
			camArr[4] = view.pose.t.at<double>(1);
			camArr[5] = view.pose.t.at<double>(2);

			camArr[6] = project.cameras.at(view.cameraId).K.at<double>(0,0);

			ceresCams.insert({vId, camArr});
		}

		for (auto& lm : project.landmarks) {

			if (!lm.second.reconstructed) continue;
			if (lm.second.observations.size() < 3) continue;

			for (auto& obs : lm.second.observations) {

				sfm::data::ImageId imgId = static_cast<sfm::data::ImageId>(obs.viewId);
				sfm::data::FeatureId fId = obs.featureId;

				double kpx = project.features.at(imgId).keypoints[static_cast<int>(fId)].pt.x;
				double kpy = project.features.at(imgId).keypoints[static_cast<int>(fId)].pt.y;

				//cx cy is constant but images may be horizontal or vertical
				double cx = project.cameras.at(static_cast<sfm::data::CameraId>(obs.viewId)).K.at<double>(0,2);
				double cy = project.cameras.at(static_cast<sfm::data::CameraId>(obs.viewId)).K.at<double>(1,2);

				ceres::CostFunction* cost_function = SimpleReprojectionError::Create(kpx, kpy, cx, cy);

				// camera , point , residuals (2,7,3)
				// camera[0, 1, 2] – angle - axis rotation.
				// camera[3, 4, 5] – translation.
				// camera[6] – focal length(fx = fy).
				problem.AddResidualBlock(
					cost_function,
					lossBA,
					ceresCams.at(static_cast<sfm::data::ViewId>(imgId)).data(),
					lm.second.xyz);
			}
		}

		// Bounds for distortion coefficients (k1,k2,p1,p2,k3)
		// problem.SetParameterLowerBound(data.intrinsics, 4, -1.0);
		// problem.SetParameterUpperBound(data.intrinsics, 4, 1.0);
		 
		for (const auto& view : project.views) {
			if (!view.second.registered) continue;
			if (view.second.pose.locked) {
				problem.SetParameterBlockConstant(ceresCams.at(view.second.cameraId).data());
			}
		}

		ceres::Solver::Options options;
		options.minimizer_progress_to_stdout = true;
		options.max_num_iterations = params.maxIters;
		options.num_threads = std::thread::hardware_concurrency();
		//options.initial_trust_region_radius = 1e+3;

		ceres::Solver::Summary summary;
		ceres::Solve(options, &problem, &summary);

		// return optimized data to project
		for (const auto& cc : ceresCams) {

			sfm::data::CameraId cId = cc.first;
			sfm::data::ViewId vId = static_cast<sfm::data::ViewId>(cId);

			cv::Mat rotVec(3, 1, CV_64F);

			rotVec.at<double>(0) = cc.second[0];
			rotVec.at<double>(1) = cc.second[1];
			rotVec.at<double>(2) = cc.second[2];

			cv::Mat rotMat;

			cv::Rodrigues(rotVec, rotMat);

			project.views.at(vId).pose.R = rotMat;

			project.views.at(vId).pose.t.at<double>(0) = cc.second[3];
			project.views.at(vId).pose.t.at<double>(1) = cc.second[4];
			project.views.at(vId).pose.t.at<double>(2) = cc.second[5];

			project.cameras.at(cId).K.at<double>(0, 0) = cc.second[6];
			project.cameras.at(cId).K.at<double>(1, 1) = cc.second[6];
		}

        return 0.0; // extract rms from ceres oooooor calculate your own
    }*/

double SimpleBundleAdjustment::Run(const BundleAdjustmentParams& params, sfm::project::Project& project)
{
	ceres::Problem problem;
	ceres::LossFunction* lossBA = new ceres::HuberLoss(4.0);

	std::unordered_map<sfm::data::ViewId, std::array<double, 6>> ceresCams;

	double commonF = 0.0;

	for (const auto& [vId, view] : project.views) {
		std::array<double, 6> camArr;

		cv::Mat rotVec;

		cv::Rodrigues(view.pose.R, rotVec);

		camArr[0] = rotVec.at<double>(0);
		camArr[1] = rotVec.at<double>(1);
		camArr[2] = rotVec.at<double>(2);

		camArr[3] = view.pose.t.at<double>(0);
		camArr[4] = view.pose.t.at<double>(1);
		camArr[5] = view.pose.t.at<double>(2);

		ceresCams.insert({ vId, camArr });

		commonF = project.cameras.at(view.cameraId).K.at<double>(0, 0); // fix that crap...
	}	

	uint32_t dbgCtrUnregistered = 0;

	for (auto& lm : project.landmarks) {

		if (!lm.second.reconstructed) continue;
		if (lm.second.observations.size() < 3) continue;

		for (auto& obs : lm.second.observations) {

			sfm::data::ImageId imgId = static_cast<sfm::data::ImageId>(obs.viewId);
			sfm::data::FeatureId fId = obs.featureId;

			{ // dbg ctr unregistered
				if (!project.views.at(obs.viewId).registered) {
					dbgCtrUnregistered++;
					continue;
				}
			}

			double kpx = project.features.at(imgId).keypoints[static_cast<int>(fId)].pt.x;
			double kpy = project.features.at(imgId).keypoints[static_cast<int>(fId)].pt.y;

			//cx cy is constant but images may be horizontal or vertical
			double cx = project.cameras.at(static_cast<sfm::data::CameraId>(obs.viewId)).K.at<double>(0, 2);
			double cy = project.cameras.at(static_cast<sfm::data::CameraId>(obs.viewId)).K.at<double>(1, 2);

			ceres::CostFunction* cost_function = SimpleReprojectionErrorCF::Create(kpx, kpy, cx, cy);

			// camera , f,  point 
			// camera[0, 1, 2] – angle - axis rotation.
			// camera[3, 4, 5] – translation.
			// f – focal length(fx = fy).
			problem.AddResidualBlock(
				cost_function,
				lossBA,
				ceresCams.at(static_cast<sfm::data::ViewId>(imgId)).data(),
				&commonF,
				lm.second.xyz);
		}
	}

	// this sometimes throws a ceres error (add param block before locking it) on some datasets.
	// should investigate as this was supposed to be a simple thing 
	// Temple dataset on DEF setting
	for (const auto& view : project.views) {
		if (!view.second.registered) continue;
		if (view.second.pose.locked) {
			//problem.SetParameterBlockConstant(ceresCams.at(view.second.cameraId).data());
		}
	}

	ceres::Solver::Options options;
	options.minimizer_progress_to_stdout = true;
	options.max_num_iterations = params.maxIters;
	options.num_threads = std::thread::hardware_concurrency();
	//options.initial_trust_region_radius = 1e+3;

	ceres::Solver::Summary summary;
	ceres::Solve(options, &problem, &summary);

	// return optimized data to project
	for (const auto& cc : ceresCams) {

		sfm::data::CameraId cId = cc.first;
		sfm::data::ViewId vId = static_cast<sfm::data::ViewId>(cId);

		cv::Mat rotVec(3, 1, CV_64F);

		rotVec.at<double>(0) = cc.second[0];
		rotVec.at<double>(1) = cc.second[1];
		rotVec.at<double>(2) = cc.second[2];

		cv::Mat rotMat;

		cv::Rodrigues(rotVec, rotMat);

		project.views.at(vId).pose.R = rotMat;

		project.views.at(vId).pose.t.at<double>(0) = cc.second[3];
		project.views.at(vId).pose.t.at<double>(1) = cc.second[4];
		project.views.at(vId).pose.t.at<double>(2) = cc.second[5];

		project.cameras.at(cId).K.at<double>(0, 0) = commonF;
		project.cameras.at(cId).K.at<double>(1, 1) = commonF;
	}

	std::cout << "DBG BA optimized common F: " << commonF << "\n";
	if (dbgCtrUnregistered > 0) {
		std::cout << "\n\n\n\n WARNING !!! \n unregistered view access in BA !!! \n dbgCtrUnregistered: " << dbgCtrUnregistered << "\n\n\n\n";
	}

	return 0.0; // extract rms from ceres oooooor calculate your own
}

}