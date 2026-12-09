#include <sfm/pipeline/SparseReconstructionNode.h>
#include <sfm/pipeline/PipelineContext.h>
#include <sfm/project/Project.h>
#include <sfm/algorithm/Timer.h>
#include <sfm/algorithm/Triangulation.h>
#include <sfm/algorithm/SimpleBundleAdjustment.h>
#include <sfm/algorithm/PreciseBundleAdjustment.h>
#include <sfm/algorithm/FeatureMatchesFilterGMS.h>

#include <opencv2/opencv.hpp> // temporary. heavy code should be moved to sfm::algorithm
//#include <opencv2/core/ocl.hpp> // only for cv::ocl::finish() to check if it helps with freezing
#include <fstream>
#include <unordered_set>
#include <optional> // temporary for testing
#include <filesystem>

//using GlobalLandmarkId = uint32_t;

// sfm::pipeline should only see high level abstractions
namespace sfm::pipeline
{
    SparseReconstructionNode::SparseReconstructionNode(algorithm::FeatureMatcher& matcher) :
        matcher_(matcher)
    {
    }

    static cv::Mat buildCameraMatrixFromFocalRatio(double imgW, double imgH, double ratio) {  // const, const, const
        cv::Mat K = cv::Mat::eye(3, 3, CV_64FC1);
        double biggerSide = std::max(imgH, imgW);
        K.at<double>(0, 0) = biggerSide * ratio; // fx
        K.at<double>(1, 1) = biggerSide * ratio; // fy
        K.at<double>(0, 2) = imgW / 2.0; // cx
        K.at<double>(1, 2) = imgH / 2.0; // cy
        return K;
    }

    static ViewGraph initSequentialRecon(sfm::project::Project& project) {

        const double focalRatio = 1.0;

        int ctr = 0;

        ViewGraph graph;

        for (const auto& img : project.images) {

            uint32_t id = img.first; // view id = img id = cam id

            sfm::data::View v;
            sfm::data::Camera c;

            // why so many ids? << this may be helpful for later "graph shenanigans"
            v.id = id;
            v.imageId = id;
            v.cameraId = id;

            c.id = id;
            c.distCoeffs = cv::Mat::zeros(5, 1, CV_64FC1);
            c.K = buildCameraMatrixFromFocalRatio(img.second.width, img.second.height, focalRatio);

            project.views.insert({ id, v });
            project.cameras.insert({ id, c });

            {
                graph.AddNode(id);

                if (ctr != project.images.size() - 1) { // if is not last
                    graph.AddEdge(id, id + 1, 0, -1.f); // thats ugly and unsafe
                }

                ctr++;
            }
        }

        return graph;
    }

    //save 3d points to xyz file (map version)
    static void savePointsToXYZ(const std::string& filename, const std::unordered_map<sfm::data::LandmarkId, sfm::data::Landmark>& landmarks)
    {
        if (landmarks.empty()) {
            std::cout << "savePointsToXYZ: landmarks empty\n";
            return;
        }

        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Failed to open file: " << filename << std::endl;
            return;
        }

        for (const auto& landmark : landmarks) {
            if (landmark.second.reconstructed) {
                file << landmark.second.xyz[0] << " " << landmark.second.xyz[1] << " " << landmark.second.xyz[2] << "\n";
            }
        }

        file.close();
    }

    // zero distortion !!! not sure about the parameters here... 
    // should triangulateFirstPair() be a method of SparseReconstructionNode? or static?
    // in the future this node will probably be an interface
    static bool triangulateFirstPair(
        const sfm::data::ViewId& v0,
        const sfm::data::ViewId& v1,
        const std::vector<cv::DMatch> matches,
        sfm::project::Project& project)
    {

        // no first pair = no reconstruction... also 5 is a little risky
        if (matches.size() < 5) {
            std::cout << "Not enough landmarks to compute essential matrix" << std::endl;
            return false;
        }

        std::vector<cv::Point2f> p2d1, p2d2; // cv::Keypoint stores cv::Point2f

        p2d1.reserve(matches.size());
        p2d2.reserve(matches.size());

        for (const auto& m : matches)
        {
            data::FeatureId kp1Id = static_cast<data::FeatureId>(m.queryIdx);
            data::FeatureId kp2Id = static_cast<data::FeatureId>(m.trainIdx);
            p2d1.push_back(project.features.at(v0).keypoints[kp1Id].pt);
            p2d2.push_back(project.features.at(v1).keypoints[kp2Id].pt);
        }

        cv::Mat inlierMask;

        cv::Mat EMat = cv::findEssentialMat(
            p2d1, p2d2,
            project.cameras.at(v0).K, project.cameras.at(v0).distCoeffs,
            project.cameras.at(v1).K, project.cameras.at(v1).distCoeffs,
            cv::RANSAC, 0.999, 1.0, inlierMask);

        // no first pair = no reconstruction...
        if (EMat.empty()) {
            std::cout << "Essential matrix computation failed for image pair (" << v0 << ", " << v1 << ")\n";
            return false;
        }

        cv::Mat outputRelRot, outputRelTrans;

        int inlierCount = cv::recoverPose(
            p2d1, p2d2,
            project.cameras.at(v0).K, project.cameras.at(v0).distCoeffs,
            project.cameras.at(v1).K, project.cameras.at(v1).distCoeffs,
            EMat, outputRelRot, outputRelTrans,
            cv::RANSAC, 0.999, 1.0,
            inlierMask
        );

        cv::Mat P1 = cv::Mat::eye(3, 4, CV_64F);
        P1 = project.cameras.at(v0).K * P1;

        cv::Mat P2(3, 4, CV_64F);
        outputRelRot.copyTo(P2(cv::Rect(0, 0, 3, 3)));
        outputRelTrans.copyTo(P2(cv::Rect(3, 0, 1, 3)));
        P2 = project.cameras.at(v1).K * P2;

        cv::Mat outputp4d;
        cv::triangulatePoints(P1, P2, p2d1, p2d2, outputp4d);

        uint32_t lmId = 0; // uint32_t lmId = static_cast<uint32_t>(project.landmarks.size());

        std::vector<uint8_t> fromLandmarks(project.features[v0].keypoints.size(), 0);
        std::vector<uint8_t> toLandmarks(project.features[v1].keypoints.size(), 0);

        for (size_t i = 0; i < matches.size(); ++i)
        {
            const double w = outputp4d.at<float>(3, i); // implicit

            if (std::abs(w) < 1e-10) continue;
            if (inlierMask.at<uchar>(i) == 0) continue;

            auto& match = matches[i];

            sfm::data::Landmark lm;

            lm.xyz[0] = outputp4d.at<float>(0, i) / w;
            lm.xyz[1] = outputp4d.at<float>(1, i) / w;
            lm.xyz[2] = outputp4d.at<float>(2, i) / w;

            lm.id = lmId;

            sfm::data::Observation obs0;
            sfm::data::Observation obs1;

            fromLandmarks[match.queryIdx] = 1;
            toLandmarks[match.trainIdx] = 1;

            obs0.featureId = static_cast<sfm::data::FeatureId>(match.queryIdx);
            obs0.viewId = v0;

            obs1.featureId = static_cast<sfm::data::FeatureId>(match.trainIdx);
            obs1.viewId = v1;

            lm.observations = { obs0, obs1 };

            lm.reconstructed = true;

            project.landmarks.insert({ lm.id, lm });

            lmId++;
        }

        std::cout << "Added: " << lmId << " landmarks to sparse reconstruction\n";

        for (int i = 0; i < fromLandmarks.size(); i++) {
            if (fromLandmarks[i] == 0) {
                sfm::data::Landmark lm;
                sfm::data::Observation obs;
                obs.featureId = static_cast<sfm::data::FeatureId>(i);
                obs.viewId = v0;
                lm.observations.push_back(obs);
                project.landmarks.insert({ lmId, lm });
                lmId++;
            }
        }

        for (int i = 0; i < toLandmarks.size(); i++) {
            if (toLandmarks[i] == 0) {
                sfm::data::Landmark lm;
                sfm::data::Observation obs;
                obs.featureId = static_cast<sfm::data::FeatureId>(i);
                obs.viewId = v1;
                lm.observations.push_back(obs);
                project.landmarks.insert({ lmId, lm });
                lmId++;
            }
        }

        project.views.at(v0).registered = true;
        project.views.at(v1).registered = true;

        project.views.at(v0).pose.locked = true; // lock the first cam for BA

        project.views.at(v1).pose.R = outputRelRot;
        project.views.at(v1).pose.t = outputRelTrans;

        return true;
    }

    sfm::data::LandmarkId findLastLandmarkId(std::unordered_map<sfm::data::LandmarkId, sfm::data::Landmark> landmarks) {
        sfm::data::LandmarkId lId = 0;
        for (const auto& [id, lm] : landmarks) {
            if (id > lId) lId = id;
        }
        return lId;
    }

    using MatchBatch = std::pair<sfm::data::ViewId, std::vector<cv::DMatch>>;


    static bool mergeView(
        const sfm::data::ViewId& newViewId,
        const std::vector<MatchBatch>& matches,
        sfm::project::Project& project)
    {
        const auto newFeaturesIt = project.features.find(newViewId);
        if (newFeaturesIt == project.features.end()) return false;

        const size_t newFeatureCount = newFeaturesIt->second.keypoints.size();

        // maps each unambiguous existing observation to its landmark
        std::unordered_map<sfm::data::ViewId, std::unordered_map<sfm::data::FeatureId, sfm::data::LandmarkId>> observationToLandmark;

        // an observation already associated with multiple landmarks is ambiguous
        std::unordered_set<uint64_t> ambiguousObservations;

        // landmarks and features already associated with the new view
        std::unordered_set<sfm::data::LandmarkId> landmarksAlreadyInNewView;
        std::vector<uint8_t> claimedNewFeatures(newFeatureCount, 0);

        const auto observationKey = [](sfm::data::ViewId viewId, sfm::data::FeatureId featureId) -> uint64_t
            {
                return (static_cast<uint64_t>(viewId) << 32) | static_cast<uint64_t>(featureId);
            };

        for (const auto& [landmarkId, landmark] : project.landmarks)
        {
            for (const auto& observation : landmark.observations)
            {
                if (observation.viewId == newViewId)
                {
                    landmarksAlreadyInNewView.insert(landmarkId);
                    if (observation.featureId < newFeatureCount) claimedNewFeatures[observation.featureId] = 1;
                    continue;
                }

                const uint64_t key = observationKey(observation.viewId, observation.featureId);

                if (ambiguousObservations.find(key) != ambiguousObservations.end())  continue;

                auto& featuresForView = observationToLandmark[observation.viewId];

                const auto existing = featuresForView.find(observation.featureId);
                if (existing == featuresForView.end())
                {
                    featuresForView.emplace(observation.featureId, landmarkId);
                }
                else if (existing->second != landmarkId)
                {
                    featuresForView.erase(existing);
                    ambiguousObservations.insert(key);
                }
            }
        }

        // only accept associations that are unique in both directions
        std::unordered_map<sfm::data::LandmarkId, std::unordered_set<sfm::data::FeatureId>> landmarkClaims;
        std::unordered_map<sfm::data::FeatureId, std::unordered_set<sfm::data::LandmarkId>> featureClaims;

        for (const auto& [sourceViewId, sourceMatches] : matches)
        {
            const auto sourceViewIt = project.views.find(sourceViewId);
            const auto sourceFeaturesIt = project.features.find(sourceViewId);

            if (sourceViewIt == project.views.end() ||
                !sourceViewIt->second.registered ||
                sourceFeaturesIt == project.features.end())
            {
                continue;
            }

            const auto sourceObservationIt = observationToLandmark.find(sourceViewId);

            if (sourceObservationIt == observationToLandmark.end()) continue;

            for (const auto& match : sourceMatches)
            {
                if (match.queryIdx < 0 || match.trainIdx < 0) continue;

                const size_t sourceFeatureIndex = static_cast<size_t>(match.queryIdx);
                const size_t newFeatureIndex = static_cast<size_t>(match.trainIdx);

                if (sourceFeatureIndex >= sourceFeaturesIt->second.keypoints.size() || newFeatureIndex >= newFeatureCount)
                {
                    continue;
                }

                const auto landmarkIt = sourceObservationIt->second.find(static_cast<sfm::data::FeatureId>(sourceFeatureIndex));

                if (landmarkIt == sourceObservationIt->second.end()) continue;

                const sfm::data::LandmarkId landmarkId = landmarkIt->second;
                const sfm::data::FeatureId newFeatureId = static_cast<sfm::data::FeatureId>(newFeatureIndex);

                if (landmarksAlreadyInNewView.find(landmarkId) != landmarksAlreadyInNewView.end())
                {
                    continue;
                }

                landmarkClaims[landmarkId].insert(newFeatureId);
                featureClaims[newFeatureId].insert(landmarkId);
            }
        }

        std::vector<std::pair<sfm::data::LandmarkId, sfm::data::FeatureId>> acceptedAssociations;

        for (const auto& [landmarkId, claimedFeatures] : landmarkClaims)
        {
            if (claimedFeatures.size() != 1) continue;

            const sfm::data::FeatureId featureId = *claimedFeatures.begin();
            const auto featureClaimIt = featureClaims.find(featureId);

            if (featureClaimIt == featureClaims.end() ||
                featureClaimIt->second.size() != 1 ||
                claimedNewFeatures[featureId])
            {
                continue;
            }

            acceptedAssociations.emplace_back(landmarkId, featureId);
        }

        for (const auto& [landmarkId, featureId] : acceptedAssociations)
        {
            sfm::data::Observation observation;
            observation.featureId = featureId;
            observation.viewId = newViewId;

            project.landmarks.at(landmarkId).observations.push_back(observation);
            claimedNewFeatures[featureId] = 1;
        }

        sfm::data::LandmarkId nextLandmarkId = 0;
        for (const auto& [landmarkId, landmark] : project.landmarks)
        {
            if (landmarkId >= nextLandmarkId) nextLandmarkId = landmarkId + 1;
        }

        uint32_t addedCount = 0;
        for (size_t featureIndex = 0; featureIndex < newFeatureCount; ++featureIndex)
        {
            if (claimedNewFeatures[featureIndex]) continue;

            sfm::data::Landmark landmark;
            landmark.id = nextLandmarkId++;

            sfm::data::Observation observation;
            observation.featureId = static_cast<sfm::data::FeatureId>(featureIndex);
            observation.viewId = newViewId;

            landmark.observations.push_back(observation);
            project.landmarks.emplace(landmark.id, std::move(landmark));
            ++addedCount;
        }

        std::cout << "Updated: " << acceptedAssociations.size() << " landmarks\n";
        std::cout << "Added: " << addedCount << " new landmarks\n";

        return true;
    }

    void estimateCamPosePnP(sfm::data::CameraId& cId, sfm::project::Project& project, bool flip2Rcw = false) {

        cv::Mat estimatedRotationVec, estimatedTranslation, pnpInliers;

        std::vector<cv::Point3d> objectPoints;
        std::vector<cv::Point2d> imagePoints;

        sfm::data::ViewId qvId = static_cast<sfm::data::ViewId>(cId);

        cv::Mat zeroDist = cv::Mat::zeros(5, 1, CV_64F);

        for (const auto& lm : project.landmarks) {

            if (lm.second.observations.size() < 2) continue; // thats probably irrelevant
            if (!lm.second.reconstructed) continue;

            bool obsFound = false;

            cv::Point2d p2d;

            for (const auto& obs : lm.second.observations) { // theoretically this should be the last element in vector
                if (obs.viewId == qvId) {
                    obsFound = true;
                    sfm::data::FeatureId fId = obs.featureId;
                    p2d.x = project.features.at(qvId).keypoints[static_cast<int>(fId)].pt.x;
                    p2d.y = project.features.at(qvId).keypoints[static_cast<int>(fId)].pt.y;
                    break;
                }
            }

            if (!obsFound) continue;

            // could check if xyz components = 0 but thats not really an indicator here
            cv::Point3d p3d = { lm.second.xyz[0], lm.second.xyz[1], lm.second.xyz[2] };

            // dbg check. set on 29.11.2026. If this never shows, delete it after some time !!!
            if (lm.second.xyz[0] == 0.0 && lm.second.xyz[0] == 0.0 && lm.second.xyz[0] == 0.0) {
                std::cout << "estimateCamPosePnP: [0,0,0] 3d point found !!!\n";
                bool wait = 1;
            }

            objectPoints.push_back(p3d);
            imagePoints.push_back(p2d);
        }

        if (objectPoints.size() != imagePoints.size()) {
            std::cout << "estimateCamPosePnP: size error\n";
            return;
        }

        if (objectPoints.size() < 4) { // not sure if this is the right amount
            std::cout << "estimateCamPosePnP: not enough points to run PnP\n";
            return;
        }        

        //    InputArray objectPoints, InputArray imagePoints,
        //    InputArray cameraMatrix, InputArray distCoeffs,
        //    OutputArray rvec, OutputArray tvec,
        //    bool useExtrinsicGuess = false, int iterationsCount = 100,
        //    float reprojectionError = 8.0, double confidence = 0.99,
        //    OutputArray inliers = noArray(), int flags = SOLVEPNP_ITERATIVE );
        const bool success = cv::solvePnPRansac(
            objectPoints,
            imagePoints,
            project.cameras.at(cId).K,
            zeroDist,
            estimatedRotationVec,
            estimatedTranslation,
            false, // use extrinsics guess - this could also be used with "last" cam pose
            1000,   // was 100
            8.0f,
            0.99,
            pnpInliers,
            cv::SOLVEPNP_SQPNP); // cv::SOLVEPNP_ITERATIVE , cv::SOLVEPNP_SQPNP

        // Ok so this happens sometimes...
        // Idea1: I don't have a better idea then to assign the missing camera pose
        // with the "last" camera pose. Until I find a better solution this will be the "exception handling" here
        // Idea2: estimate cam pose from matches like in the first pair and transform it to fit reconstruction coords 
        if (!success || pnpInliers.rows < 4) {
            std::cout << "estimateCamPosePnP: PnP failed\n";
            // fill "this" camera pose with the "last" camera pose and print a warning. 
            return; 
        }

        std::cout << "estimateCamPosePnP: PnP inliers: " << pnpInliers.rows << "\n";

        auto& view = project.views.at(qvId);

        cv::Mat rotationMat;

        cv::Rodrigues(estimatedRotationVec, rotationMat);

        if (flip2Rcw) {
            cv::Mat Rcw = rotationMat.t();
            cv::Mat cameraPosition = -Rcw * estimatedTranslation;
            view.pose.R = Rcw;
            view.pose.t = cameraPosition;
        }
        else {
            view.pose.R = rotationMat;
            view.pose.t = estimatedTranslation;            
        }
        view.registered = true;
    }

    void retriangulateAllLandmarks(sfm::project::Project& project) {
        for (auto& lm : project.landmarks) {            
            sfm::algorithm::retriangulateLandmark(lm.second, project);
        }
    }

    static std::vector<std::pair<sfm::data::LandmarkId, double>> calcReprojectionError(sfm::project::Project& project)
    {
        std::vector<std::pair<sfm::data::LandmarkId, double>> lmre;

        double globalRMS = 0.0;
        int denom = 0;

        for (const auto& [lmId, lm] : project.landmarks)
        {
            if (!lm.reconstructed || lm.observations.empty())
                continue;

            double lmSquaredError = 0.0;

            const cv::Mat X = (cv::Mat_<double>(3, 1) << lm.xyz[0], lm.xyz[1], lm.xyz[2]);

            for (const auto& obs : lm.observations)
            {
                const sfm::data::FeatureId fId = obs.featureId;
                const sfm::data::ViewId vId = obs.viewId;

                const sfm::data::ImageId imgId = static_cast<sfm::data::ImageId>(vId);

                const size_t kpIdx = static_cast<size_t>(fId);

                const cv::KeyPoint& kp = project.features.at(imgId).keypoints.at(kpIdx);

                const auto& pose = project.views.at(vId).pose;

                const auto& cam = project.cameras.at(static_cast<sfm::data::CameraId>(vId));

                // w2c transformation
                cv::Mat Xc = pose.R * X + pose.t;

                // invalid projections
                if (Xc.at<double>(2) <= 1e-9) continue;

                const double x = Xc.at<double>(0) / Xc.at<double>(2);
                const double y = Xc.at<double>(1) / Xc.at<double>(2);

                // no distortion
                const double u = cam.K.at<double>(0, 0) * x + cam.K.at<double>(0, 1) * y + cam.K.at<double>(0, 2);
                const double v = cam.K.at<double>(1, 0) * x + cam.K.at<double>(1, 1) * y + cam.K.at<double>(1, 2);

                const double dx = kp.pt.x - u;
                const double dy = kp.pt.y - v;

                lmSquaredError += dx * dx + dy * dy;
            }

            const double lmRms = std::sqrt(lmSquaredError / lm.observations.size());

            globalRMS += lmRms;
            denom++;

            lmre.emplace_back(lmId, lmRms);
        }

        globalRMS /= denom;

        std::cout << "Global landmark reprojection error RMS: " << globalRMS << "\n";

        return lmre;
    }

    static bool saveCameraPoseToXYZ(
        const std::filesystem::path& filename,
        const sfm::data::Pose& pose)
    {
        if (pose.R.rows != 3 || pose.R.cols != 3 ||
            pose.t.total() != 3)
        {
            std::cerr << "Invalid camera pose; could not save: "
                << filename.string() << '\n';
            return false;
        }

        cv::Mat rotation;
        cv::Mat translation;
        pose.R.convertTo(rotation, CV_64F);
        pose.t.convertTo(translation, CV_64F);
        translation = translation.reshape(1, 3);

        const cv::Mat cameraToWorldRotation = rotation.t();
        const cv::Mat cameraCenter = -cameraToWorldRotation * translation;

        // frustum dimensions are in reconstruction-world units.
        constexpr double frustumDepth = 0.1;
        constexpr double halfWidth = 0.05;
        constexpr double halfHeight = 0.04;

        const cv::Point3d cameraLocalPoints[] =
        {
            { 0.0, 0.0, 0.0 },
            { -halfWidth, -halfHeight, frustumDepth },
            { halfWidth, -halfHeight, frustumDepth },
            { halfWidth, halfHeight, frustumDepth },
            { -halfWidth, halfHeight, frustumDepth }
        };

        std::error_code error;
        std::filesystem::create_directories(filename.parent_path(), error);
        if (error)
        {
            std::cerr << "Could not create directory for: "
                << filename.string() << '\n';
            return false;
        }

        std::ofstream file(filename);
        if (!file.is_open())
        {
            std::cerr << "Failed to open file: "
                << filename.string() << '\n';
            return false;
        }

        for (const auto& localPoint : cameraLocalPoints)
        {
            const cv::Mat pointInCamera = (cv::Mat_<double>(3, 1) <<
                localPoint.x, localPoint.y, localPoint.z);
            const cv::Mat pointInWorld =
                cameraCenter + cameraToWorldRotation * pointInCamera;

            file << pointInWorld.at<double>(0) << ' '
                << pointInWorld.at<double>(1) << ' '
                << pointInWorld.at<double>(2) << " 255 0 0\n";
        }

        return true;
    }

    // for sequential graph only (for now)
    void SparseReconstructionNode::Execute(PipelineContext& context)
    {
        sfm::project::Project& project = context.Project();

        int ctr = 0;

        const bool filterGMS = true;

        viewGraph_ = initSequentialRecon(project);

        for (auto& node : viewGraph_.GetNodes())
        {
            sfm::data::ViewId fromViewId = node.Id;

            sfm::data::FeatureSet& fromFeats = project.features[node.Id];

            std::vector<ViewEdge>& edges = node.Neighbors;

            if (edges.empty()) continue;

            sfm::data::ViewId toViewId = edges[0].Target; // in a sequential graph each node only has 1 edge (except last)

            sfm::data::FeatureSet& toFeats = project.features[toViewId];

            std::vector<MatchBatch> matches;

            if (ctr == 0)
            {                
                MatchBatch localBM;
                localBM.first = fromViewId;
                localBM.second = matcher_.Match(fromFeats, toFeats, fromViewId, toViewId);

                if (filterGMS) {
                    sfm::algorithm::FeatureMatchesFilteringParams fmfGMSParams;

                    fmfGMSParams.img1Size = {
                        project.images.at(project.views.at(fromViewId).cameraId).width,
                        project.images.at(project.views.at(fromViewId).cameraId).height
                    };
                  fmfGMSParams.img2Size = { 
                        project.images.at(project.views.at(toViewId).cameraId).width,
                       project.images.at(project.views.at(toViewId).cameraId).height
                    };

                    sfm::algorithm::FeatureMatchesFilterGMS fmfGMS(fmfGMSParams);
                    fmfGMS.Filter(localBM.second, fromFeats, toFeats);
                }
                matches.emplace_back(localBM);
            }

            /*
            for (const auto& view : project.views)
            {
                if (!view.second.registered) continue;

                const sfm::data::ViewId registeredFromViewId = view.second.id;
                const auto& registeredFromFeatures = project.features.at(registeredFromViewId);

                MatchBatch localBM;
                localBM.first = registeredFromViewId;
                localBM.second = matcher_.Match(registeredFromFeatures, toFeats, registeredFromViewId, toViewId);

                if (filterGMS) {
                    sfm::algorithm::FeatureMatchesFilteringParams fmfGMSParams;

                    fmfGMSParams.img1Size = {
                        project.images.at(project.views.at(registeredFromViewId).cameraId).width,
                        project.images.at(project.views.at(registeredFromViewId).cameraId).height
                    };
                    fmfGMSParams.img2Size = {
                        project.images.at(project.views.at(toViewId).cameraId).width,
                        project.images.at(project.views.at(toViewId).cameraId).height
                    };

                    sfm::algorithm::FeatureMatchesFilterGMS fmfGMS(fmfGMSParams);
                    fmfGMS.Filter(localBM.second, registeredFromFeatures, toFeats);
                }

                // at least 5 (PnP). Dont put crap in the vector for no reason
                if (localBM.second.size() > 4) { 
                    matches.emplace_back(localBM);
                }
            }*/

            { // openmp version of above. it probably only makes sense for the flann matcher

                std::vector<sfm::data::FeatureSet> fs1Vec;
                std::vector<sfm::data::CameraId> cId1Vec;
                
                for (const auto& view : project.views)
                {
                    if (!view.second.registered) continue;

                    const sfm::data::ViewId registeredFromViewId = view.second.id;

                    if (!project.features.at(registeredFromViewId).keypoints.empty()) {
                        fs1Vec.push_back(project.features.at(registeredFromViewId));
                        cId1Vec.push_back(view.second.cameraId);
                    }
                }

                auto matchesRaw = matcher_.Match(fs1Vec, toFeats, cId1Vec, toViewId);

                //matches.resize(matchesRaw.size()); // GMS could filter out all matches and I need more then 4

                for (int i = 0; i < matchesRaw.size(); i++) {

                    MatchBatch localBM;
                    localBM.first = cId1Vec[i];
                    localBM.second = matchesRaw[i]; // std::move?

                    if (filterGMS) {
                        sfm::algorithm::FeatureMatchesFilteringParams fmfGMSParams;

                        fmfGMSParams.img1Size = {
                            project.images.at(cId1Vec[i]).width,
                            project.images.at(cId1Vec[i]).height
                        };
                        fmfGMSParams.img2Size = {
                            project.images.at(project.views.at(toViewId).cameraId).width,
                            project.images.at(project.views.at(toViewId).cameraId).height
                        };

                        sfm::algorithm::FeatureMatchesFilterGMS fmfGMS(fmfGMSParams);
                        fmfGMS.Filter(localBM.second, fs1Vec[i], toFeats);
                    }

                    if (localBM.second.size() > 4) {
                        matches.push_back(localBM); // std::move?
                    }
                }
            }

            if (ctr == 0)
            {
                if (matches.empty() || !triangulateFirstPair(
                        fromViewId,
                        toViewId,
                        matches.front().second,
                        project))
                {
                    std::cout << "Fatal error, first pair could not be reconstructed\n";
                    return;
                }
            }
            else
            {
                if (!mergeView(toViewId, matches, project))
                {
                    std::cout << "Fatal error, mergeView failed at view: " << toViewId << "\n";
                }

                // register the view only after pose estimation succeeds.            
                estimateCamPosePnP(toViewId, project, false); // view is registered if PnP doesn't fail << i think the view registration should happen here, not inside the function

                auto lmRe = calcReprojectionError(project); // dbg

                retriangulateAllLandmarks(project);

                lmRe = calcReprojectionError(project); // dbg

                sfm::algorithm::BundleAdjustmentParams BAParams;

                BAParams.maxIters = 1000;
                BAParams.stopRMS;

                sfm::algorithm::SimpleBundleAdjustment sba;

                double rms = sba.Run(BAParams, project);

                lmRe = calcReprojectionError(project); // dbg

                ///////////////// !!! DBG !!! //////////////////////////////////////////////////////////////////////////////
                // this was not here before. Investigating decreasing PnP inliers !!!
                // it seems that second retriangulation helps alot with the number of PnP inliers in subsequent iterations
                // it makes the inliers INCREASE instead of DECREASE on crazyhorse so this is probably the right move
                // i'm leaving it uncommented for now
                retriangulateAllLandmarks(project); 
                ///////////////// !!! END !!! //////////////////////////////////////////////////////////////////////////////
            }

            for (const auto& [viewId, view] : project.views)
            {
                if (!view.registered)
                    continue;

                const std::filesystem::path poseFileName =
                    std::filesystem::path("dbg/cams") /
                    ("camera_pose_" + std::to_string(viewId) + ".xyz");

                saveCameraPoseToXYZ(poseFileName, view.pose);
            }

            std::string outputFileName = "dbg\\output_points_" + std::to_string(ctr) + ".xyz";
            savePointsToXYZ(outputFileName, project.landmarks);
            ctr++;

            //cv::ocl::finish();

        }  // main loop

        sfm::algorithm::BundleAdjustmentParams pbaParams;
        pbaParams.maxIters = 1000;
        sfm::algorithm::PreciseBundleAdjustment pba;
        calcReprojectionError(project);
        pba.Run(pbaParams, project);
        calcReprojectionError(project);
        retriangulateAllLandmarks(project);
        calcReprojectionError(project);
        savePointsToXYZ("dbg\\preciseBA.xyz", project.landmarks);

        //dbg print optimized camera data
        {
            for (const auto& cam : project.cameras) {
                auto cId = cam.first;               
                std::cout << "View " << cId << "\n" << cam.second.K << "\n" << cam.second.distCoeffs << "\n\n";
            }
        }
    }     
}