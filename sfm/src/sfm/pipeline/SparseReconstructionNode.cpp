#include <sfm/pipeline/SparseReconstructionNode.h>
#include <sfm/pipeline/PipelineContext.h>
#include <sfm/project/Project.h>
#include <sfm/algorithm/Timer.h>
#include <sfm/algorithm/Triangulation.h>
#include <sfm/algorithm/SimpleBundleAdjustment.h>

#include <opencv2/opencv.hpp> // temporary. heavy code should be moved to sfm::algorithm
#include <fstream>
#include <unordered_set>
#include <optional> // temporary for testing

using GlobalLandmarkId = uint32_t;

// sfm::pipeline should only see high level abstractions
namespace sfm::pipeline
{
    SparseReconstructionNode::SparseReconstructionNode(algorithm::FeatureMatcher& matcher) :
        matcher_(matcher)
    {
    }

    static cv::Mat buildCameraMatrixFromFocalRatio(double imgW, double imgH, double ratio) {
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

    
    static bool mergeView(
        const sfm::data::ViewId& newViewId,
        const std::vector<std::vector<cv::DMatch>> matches,
        sfm::project::Project& project)
    {
        uint32_t updatedCtr = 0;
        uint32_t unpairedCtr = 0;

        std::vector<uint8_t> toFeatsLm(project.features.at(newViewId).keypoints.size(), 0);

        sfm::data::LandmarkId lastAddedLandmarkId = findLastLandmarkId(project.landmarks) + 1;

        // existing landmarks first
        for (auto& elm : project.landmarks) { // elm = existing landmarks

            bool foundMatch = false;

            for (auto& obs : elm.second.observations) {

                sfm::data::FeatureId elmObsFeatId = obs.featureId;
                sfm::data::ViewId elmObsViewId = obs.viewId;

                for (const auto& mpc : matches) { // mpc = matches per cam

                    sfm::data::ViewId matchFromViewId = static_cast<sfm::data::ViewId>(mpc[0].imgIdx); // may throw vsoor if vector is empty (good indicator somethings wrong)

                    if (matchFromViewId != elmObsViewId) continue; // ?

                    for (int m = 0; m < mpc.size(); m++) {

                        const auto& match = mpc[m];

                        sfm::data::FeatureId matchFromFeatId = static_cast<sfm::data::FeatureId>(match.queryIdx);
                        sfm::data::FeatureId matchToFeatId = static_cast<sfm::data::FeatureId>(match.trainIdx);

                        if (elmObsFeatId == matchFromFeatId) {
                            
                            foundMatch = true;

                            sfm::data::Observation newObs;

                            newObs.featureId = matchToFeatId;
                            newObs.viewId = newViewId;

                            elm.second.observations.push_back(newObs);

                            updatedCtr++;

                            toFeatsLm[match.trainIdx] = 1;                           
                        }                       
                    }
                }
            }
        }

        
        uint32_t addedCtr = 0;

        for (int i = 0; i < toFeatsLm.size(); i++) {
            if (toFeatsLm[i] == 0) {  // if unpaired
                sfm::data::Observation obs;
                obs.featureId = static_cast<sfm::data::FeatureId>(i);
                obs.viewId = newViewId;
                sfm::data::Landmark lm;
                lm.observations.push_back(obs);
                lm.id = lastAddedLandmarkId;
                project.landmarks.insert({ lastAddedLandmarkId, lm });
                lastAddedLandmarkId++;
                addedCtr++;
            }
        }

        std::cout << "Updated: " << updatedCtr << " landmarks\n";
        std::cout << "Added: " << addedCtr << " new landmarks\n";

        project.views.at(newViewId).registered = true;
        return true;
    }   

    void estimateCamPosePnP(sfm::data::CameraId& cId, sfm::project::Project& project, bool flip2Rcw = false) {

        cv::Mat estimatedRotationVec, estimatedTranslation, pnpInliers;

        std::vector<cv::Point3d> objectPoints;
        std::vector<cv::Point2d> imagePoints;

        sfm::data::ViewId qvId = static_cast<sfm::data::ViewId>(cId);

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

        cv::Mat zeroDist = cv::Mat::zeros(5, 1, CV_64F);

        const bool success = cv::solvePnPRansac(
            objectPoints,
            imagePoints,
            project.cameras.at(cId).K,
            zeroDist,
            estimatedRotationVec,
            estimatedTranslation,
            pnpInliers);

        if (!success || pnpInliers.rows < 4) {
            std::cout << "estimateCamPosePnP: PnP failed\n";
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
    }

    void retriangulateAllLandmarks(sfm::project::Project& project, bool notReconstructedOnly = true) {
        for (auto& lm : project.landmarks) {
            if (notReconstructedOnly) {
                if (lm.second.reconstructed) continue;
            }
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

            const double lmRms = std::sqrt(
                lmSquaredError / lm.observations.size());

            globalRMS += lmRms;
            denom++;

            lmre.emplace_back(lmId, lmRms);
        }

        globalRMS /= denom;

        std::cout << "Global landmark reprojection error RMS: " << globalRMS << "\n";

        return lmre;
    }


    // for sequential graph only (for now)
    void SparseReconstructionNode::Execute(PipelineContext& context)
    {
        sfm::project::Project& project = context.Project();

        int ctr = 0;

        viewGraph_ = initSequentialRecon(project);

        ctr = 0;

        for (auto& node : viewGraph_.GetNodes())
        {
            sfm::data::ViewId fromViewId = node.Id;

            sfm::data::FeatureSet& fromFeats = project.features[node.Id];

            std::vector<ViewEdge>& edges = node.Neighbors;

            if (edges.empty()) continue;

            sfm::data::ViewId toViewId = edges[0].Target; // in a sequential graph each node only has 1 edge (except last)

            sfm::data::FeatureSet& toFeats = project.features[toViewId];

            std::vector<std::vector<cv::DMatch>> matches; // local to node (nodeMatches?)

            if (ctr == 0) { // first match from->to                
                matches.push_back(matcher_.Match(fromFeats, toFeats, fromViewId, toViewId));
            }

            // try to gather matches from registered views if present (first pass will skip this loop)
            for (const auto& view : project.views) {
                if (!view.second.registered) continue;
                sfm::data::ViewId registeredFromViewId = view.second.id;
                sfm::data::FeatureSet registeredFromFeats = project.features.at(registeredFromViewId); // will throw if not present (good)
                matches.push_back(matcher_.Match(registeredFromFeats, toFeats, registeredFromViewId, toViewId));
            }

            if (ctr == 0) {
                if (!triangulateFirstPair(fromViewId, toViewId, matches[0], project)) { // this adds landmarks internally (and locks the first pose) 
                    std::cout << "Fatal error, first pair could not be reconstructed\n";
                }              
            }
            else {
                if (!mergeView(toViewId, matches, project)) { // this should add landmarks internally  
                    std::cout << "Fatal error, mergeView failed at view: " << toViewId << "\n";
                }

                estimateCamPosePnP(toViewId, project, false);

                auto lmRe = calcReprojectionError(project);

                retriangulateAllLandmarks(project);

                lmRe = calcReprojectionError(project);

                //bundle adjustment 5-10 itrs
                sfm::algorithm::BundleAdjustmentParams BAParams;

                BAParams.maxIters = 1000;
                BAParams.stopRMS;

                sfm::algorithm::SimpleBundleAdjustment ba;

                double rms = ba.Run(BAParams, project);

                bool wait = 1;

            }

            std::string outputFileName = "dbg\\output_points_" + std::to_string(ctr) + ".xyz";
            savePointsToXYZ(outputFileName, project.landmarks);
            ctr++;
        }
    }
}

/* static std::vector<std::pair<sfm::data::LandmarkId, double>> calcReprojectionError(sfm::project::Project& project) {
        
        std::vector<std::pair<sfm::data::LandmarkId, double>> lmre; // lmId, reprojection error value px

        for (const auto& [lmId, lm] : project.landmarks) {            

            if (!lm.reconstructed) continue;

            lm.xyz; // 3d point double[3]

            double lmRms = 0.0; // combined landmark RMS
            
            for (int i = 0; i < lm.observations.size(); i++) {

                sfm::data::FeatureId fId = lm.observations[i].featureId;
                sfm::data::ViewId vId = lm.observations[i].viewId;
                sfm::data::ImageId imgId = static_cast<sfm::data::ImageId>(vId);
                size_t kpIdx = static_cast<size_t>(fId);

                cv::KeyPoint kp = project.features.at(imgId).keypoints[kpIdx];

                cv::Mat poseR = project.views.at(vId).pose.R;
                cv::Mat poset = project.views.at(vId).pose.t;

                // project lm.xyz to vId assuming zero distortions
                // calculate landmark RMS for this view
                // add/append to lmRms

            }

            lmRms /= lm.observations.size(); // assuming average (not implying, just a guess)

            lmre.push_back(std::make_pair(lmId, lmRms));

        }

        return lmre;
    }*/

/*  merge from Gepetto, kinda works but still no luck
    static bool mergeView(
        const sfm::data::ViewId& newViewId,
        const std::vector<std::vector<cv::DMatch>> matches,
        sfm::project::Project& project)
    {
        using namespace sfm::data;

        const size_t featureCount =
            project.features.at(newViewId).keypoints.size();

        // (ViewId, FeatureId) -> LandmarkId
        std::map<std::pair<ViewId, FeatureId>, LandmarkId> observationIndex;

        for (const auto& [lmId, landmark] : project.landmarks)
        {
            for (const auto& obs : landmark.observations)
            {
                observationIndex.emplace(
                    std::make_pair(obs.viewId, obs.featureId),
                    lmId);
            }
        }

        // Collect candidate associations.
        std::map<LandmarkId, std::set<FeatureId>> landmarkClaims;
        std::map<FeatureId, std::set<LandmarkId>> featureClaims;

        for (const auto& mpc : matches)
        {
            if (mpc.empty())
                continue;

            const ViewId fromViewId =
                static_cast<ViewId>(mpc[0].imgIdx);

            for (const auto& match : mpc)
            {
                if (match.queryIdx < 0 || match.trainIdx < 0)
                    continue;

                const FeatureId fromFeature =
                    static_cast<FeatureId>(match.queryIdx);

                const FeatureId toFeature =
                    static_cast<FeatureId>(match.trainIdx);

                if (toFeature >= featureCount)
                    continue;

                auto it = observationIndex.find(
                    { fromViewId, fromFeature });

                if (it == observationIndex.end())
                    continue;

                const LandmarkId lmId = it->second;

                landmarkClaims[lmId].insert(toFeature);
                featureClaims[toFeature].insert(lmId);
            }
        }

        uint32_t landmarkConflictCtr = 0;
        uint32_t featureConflictCtr = 0;

        std::map<LandmarkId, FeatureId> acceptedUpdates;

        for (const auto& [lmId, features] : landmarkClaims)
        {
            if (features.size() != 1)
            {
                landmarkConflictCtr++;
                continue;
            }

            const FeatureId featureId = *features.begin();

            if (featureClaims[featureId].size() != 1)
            {
                featureConflictCtr++;
                continue;
            }

            acceptedUpdates.emplace(lmId, featureId);
        }

        // Track which new-view features are already associated.
        std::vector<uint8_t> toFeatsLm(featureCount, 0);

        // Apply accepted updates.
        for (const auto& [lmId, featureId] : acceptedUpdates)
        {
            Observation obs;
            obs.featureId = featureId;
            obs.viewId = newViewId;

            project.landmarks.at(lmId).observations.push_back(obs);

            toFeatsLm[featureId] = 1;
        }

        // Create new landmarks for unassociated features.
        LandmarkId nextId =
            findLastLandmarkId(project.landmarks) + 1;

        uint32_t addedCtr = 0;

        for (FeatureId i = 0; i < featureCount; i++)
        {
            if (toFeatsLm[i])
                continue;

            Landmark lm;
            lm.id = nextId++;

            Observation obs;
            obs.featureId = i;
            obs.viewId = newViewId;

            lm.observations.push_back(obs);

            project.landmarks.emplace(lm.id, std::move(lm));

            addedCtr++;
        }
        std::cout << "Updated: " << acceptedUpdates.size() << '\n';
        std::cout << "Landmark conflicts: " << landmarkConflictCtr << '\n';
        std::cout << "Feature conflicts: " << featureConflictCtr << '\n';

        project.views.at(newViewId).registered = true;

        return true;
    }*/

/*
using GlobalLandmarkId = uint32_t;

// sfm::pipeline should only see high level abstractions
namespace sfm::pipeline
{
    SparseReconstructionNode::SparseReconstructionNode(algorithm::FeatureMatcher& matcher) :
        matcher_(matcher)
    {
    }

    static cv::Mat buildCameraMatrixFromFocalRatio(double imgW, double imgH, double ratio) {
        cv::Mat K = cv::Mat::eye(3, 3, CV_64FC1);
        double biggerSide = std::max(imgH, imgW);
        K.at<double>(0, 0) = biggerSide * ratio; // fx
        K.at<double>(1, 1) = biggerSide * ratio; // fy
        K.at<double>(0, 2) = imgW / 2.0; // cx
        K.at<double>(1, 2) = imgH / 2.0; // cy
        return K;
    }

    //save 3d points to xyz file
    static void savePointsToXYZ(const std::string& filename, const std::vector<sfm::data::Landmark>& landmarks)
    {
        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Failed to open file: " << filename << std::endl;
            return;
        }

        for (const auto& landmark : landmarks) {
            file << landmark.xyz[0] << " " << landmark.xyz[1] << " " << landmark.xyz[2] << "\n";
        }

        file.close();
    }

    // deprecated (hopefully), new version works on cv::DMatch
    void sortFeats(
        const sfm::data::FeatureSet& fromFeatures,
        const sfm::data::FeatureSet& toFeatures,
        const std::vector<sfm::data::Landmark>& triangulatedLandmarks,
        std::vector<sfm::data::FeatureId>& featsFrom,
        std::vector<sfm::data::FeatureId>& featsTo,
        std::vector<std::pair<sfm::data::FeatureId, sfm::data::FeatureId>>& featsCommon) {

        // gepetto says uint8_t is faster then bool in a vector... hmmm
        std::vector<uint8_t> fromMatched(fromFeatures.keypoints.size(), 0);
        std::vector<uint8_t> toMatched(toFeatures.keypoints.size(), 0);

        // pass1 collect matches and mark matched features
        for (const sfm::data::Landmark& lm : triangulatedLandmarks)
        {
            const uint32_t fromId = static_cast<uint32_t>(lm.observations[0].featureId); // match.queryIdx
            const uint32_t toId = static_cast<uint32_t>(lm.observations[1].featureId); //   match.trainIdx
            featsCommon.push_back(std::make_pair(fromId, toId));
            fromMatched[fromId] = 1;
            toMatched[toId] = 1;
        }

        // pass2 collect unmatched features
        for (uint32_t i = 0; i < fromMatched.size(); ++i)
        {
            if (!fromMatched[i])  featsFrom.push_back(i);
        }

        for (uint32_t i = 0; i < toMatched.size(); ++i)
        {
            if (!toMatched[i]) featsTo.push_back(i);
        }
    }

    void sortFeats(
        const sfm::data::FeatureSet& fromFeatures,
        const sfm::data::FeatureSet& toFeatures,
        const std::vector<cv::DMatch>& matches,
        std::vector<sfm::data::FeatureId>& featsFrom,
        std::vector<sfm::data::FeatureId>& featsTo,
        std::vector<std::pair<sfm::data::FeatureId, sfm::data::FeatureId>>& featsCommon) {

        // gepetto says uint8_t is faster then bool in a vector... hmmm
        std::vector<uint8_t> fromMatched(fromFeatures.keypoints.size(), 0);
        std::vector<uint8_t> toMatched(toFeatures.keypoints.size(), 0);

        // pass1 collect matches and mark matched features
        for (const auto& m : matches)
        {
            const sfm::data::FeatureId fromId = static_cast<sfm::data::FeatureId>(m.queryIdx); // match.queryIdx
            const sfm::data::FeatureId toId = static_cast<sfm::data::FeatureId>(m.trainIdx); //   match.trainIdx
            featsCommon.push_back(std::make_pair(fromId, toId));
            fromMatched[fromId] = 1;
            toMatched[toId] = 1;
        }

        // pass2 collect unmatched features
        for (uint32_t i = 0; i < fromMatched.size(); ++i)
        {
            if (!fromMatched[i])  featsFrom.push_back(i);
        }

        for (uint32_t i = 0; i < toMatched.size(); ++i)
        {
            if (!toMatched[i]) featsTo.push_back(i);
        }
    }

    // this is not a storage, this is a "fastlookupable" container for reconstruction only. fast but memory heavy
    struct JoinedFeatures {

        void addFirstLandmarks(sfm::data::CameraId fromCId, sfm::data::CameraId toCId, std::vector<std::pair<sfm::data::FeatureId, sfm::data::FeatureId>> featsCommon) {
            for (size_t i = 0; i < featsCommon.size(); i++) {  // int > size_t
                sfm::data::FeatureId fromFt = featsCommon[i].first;
                sfm::data::FeatureId toFt = featsCommon[i].second;
                landmarks[lastGlobalId][fromCId] = fromFt;
                landmarks[lastGlobalId][toCId] = toFt;
                lastGlobalId++;
            }
        }

        void addSingles(sfm::data::CameraId cId, std::vector<sfm::data::FeatureId>& featsById) {
            auto& singlesList = singles[cId];
            for (sfm::data::FeatureId fId : featsById) {
                // avoid duplicates
                if (std::find(singlesList.begin(), singlesList.end(), fId) == singlesList.end()) {
                    singlesList.push_back(fId);
                }
            }
        }

        void mergeView(sfm::data::CameraId newCamId, std::vector<std::vector<cv::DMatch>> matchVec) {

            std::vector<std::vector<cv::DMatch>> remnants; // matches that weren't used for landmarks

            for (auto& matches : matchVec) {

                std::vector<cv::DMatch> remnantsPerCam;
                sfm::data::CameraId matchesCidLeft = static_cast<sfm::data::CameraId>(matches[0].imgIdx);

                for (auto& match : matches) {

                    sfm::data::FeatureId queryId = static_cast<sfm::data::FeatureId>(match.queryIdx);
                    sfm::data::FeatureId trainId = static_cast<sfm::data::FeatureId>(match.trainIdx);

                    bool foundLandmark = false;  // false !!!

                    for (auto& landmark : landmarks) {

                        auto camIt = landmark.second.find(matchesCidLeft);

                        if (camIt == landmark.second.end()) {
                            continue;
                        }

                        sfm::data::FeatureId testedFeatId = landmark.second.at(matchesCidLeft);

                        if (queryId == testedFeatId) {
                            landmark.second[newCamId] = trainId;
                            foundLandmark = true;
                            break;
                        }
                    }
                    if (!foundLandmark) {
                        remnantsPerCam.push_back(match);
                    }
                }
                if (remnantsPerCam.size() > 0) {
                    remnants.push_back(remnantsPerCam);
                }
            }

            // process remnants (unmatched singles)
            std::unordered_set<sfm::data::FeatureId> newUniqueSingleIds;

            int dbgCtr = 0;

            for (auto& remnantsPerCam : remnants) {

                sfm::data::CameraId matchesCidLeft = static_cast<sfm::data::CameraId>(remnantsPerCam[0].imgIdx);

                auto it = singles.find(matchesCidLeft);

                if (it == singles.end()) {
                    continue;
                }

                for (auto& remnant : remnantsPerCam) {
                    sfm::data::FeatureId leftFeatId = static_cast<sfm::data::FeatureId>(remnant.queryIdx);
                    sfm::data::FeatureId rightFeatId = static_cast<sfm::data::FeatureId>(remnant.trainIdx);

                    // add unmatched left feature to left camera's singles << not sure about this
                    if (std::find(singles[matchesCidLeft].begin(), singles[matchesCidLeft].end(), leftFeatId) == singles[matchesCidLeft].end()) {
                        singles[matchesCidLeft].push_back(leftFeatId);
                        dbgCtr++;
                    }

                    // add unmatched right feature to new camera's singles
                    newUniqueSingleIds.insert(rightFeatId);
                }
            }

            singles[newCamId].insert(singles[newCamId].end(), newUniqueSingleIds.begin(), newUniqueSingleIds.end());
        }

        std::unordered_map<GlobalLandmarkId, std::unordered_map<sfm::data::CameraId, sfm::data::FeatureId>> landmarks;
        std::unordered_map<sfm::data::CameraId, std::vector<sfm::data::FeatureId>> singles;
        GlobalLandmarkId lastGlobalId = 0;
    };

    void SparseReconstructionNode::Execute(PipelineContext& context)
    {
        auto& project = context.Project();

        ViewGraph viewGraph;

        int ctr = 0;

        // construct viewgraph to represent pairs
        for (const auto& [id, image] : project.images)
        {
            viewGraph.AddNode(id);
            viewGraph.AddEdge(id, id+1, 0, 0.0f);
            ctr++;
            if (ctr == project.images.size() - 1) break;
        }

        JoinedFeatures joinedFeats;

        ctr = 0;

        uint32_t globalLandmarkId = 0;

        std::vector<sfm::data::Landmark> triangulatedLandmarks;

        for (auto& node : viewGraph.GetNodes())
        {
            auto& fromFeatures = project.features[node.Id];

            for (auto& edge : node.Neighbors)
            {
                auto& toFeatures = project.features[edge.Target];

                std::vector<sfm::data::FeatureId> featsFrom, featsTo;
                std::vector<std::pair<sfm::data::FeatureId, sfm::data::FeatureId>> featsCommon;
                //std::vector<sfm::data::Landmark> triangulatedLandmarks;

                if (ctr == 0) {

                    Timer t1("Feature Matching");
                    // those should actually be just "Matches" but i don't want to create a separate struct just for 1 iteration
                    auto matches = matcher_.Match(fromFeatures, toFeatures, node.Id, edge.Target);
                    t1.Stop();

                    std::cout << "Found: " << matches.size() << " raw matches\n";

                    std::vector<cv::Point2f> p2d1, p2d2; // cv::Keypoint stores cv::Point2f

                    p2d1.reserve(matches.size());
                    p2d2.reserve(matches.size());

                    for (const auto& m : matches)
                    {
                        data::FeatureId kp1Id = static_cast<data::FeatureId>(m.queryIdx);
                        data::FeatureId kp2Id = static_cast<data::FeatureId>(m.trainIdx);
                        p2d1.push_back(fromFeatures.keypoints[kp1Id].pt);
                        p2d2.push_back(toFeatures.keypoints[kp2Id].pt);
                    }

                    // triangulate
                    cv::Mat K1 = buildCameraMatrixFromFocalRatio(project.images[node.Id].width, project.images[node.Id].height, 1.0);
                    cv::Mat K2 = buildCameraMatrixFromFocalRatio(project.images[edge.Target].width, project.images[edge.Target].height, 1.0);
                    cv::Mat zeroDist = cv::Mat::zeros(1, 5, CV_64F);

                    if (matches.size() < 5) {
                        std::cout << "Not enough landmarks to compute essential matrix" << std::endl;
                        continue;
                    }

                    cv::Mat inlierMask;

                    cv::Mat EMat = cv::findEssentialMat(
                        p2d1, p2d2,
                        K1, zeroDist,
                        K2, zeroDist,
                        cv::RANSAC, 0.999, 1.0, inlierMask);

                    if (EMat.empty()) {
                        std::cout << "Essential matrix computation failed for image pair (" << node.Id << ", " << edge.Target << "). Skipping this pair." << std::endl;
                        continue;
                    }

                    cv::Mat outputRelRot, outputRelTrans;

                    int inlierCount = cv::recoverPose(EMat, p2d1, p2d2, K1, outputRelRot, outputRelTrans, inlierMask);

                    edge.InlierCount = inlierCount;

                    cv::Mat P1 = cv::Mat::eye(3, 4, CV_64F);
                    P1 = K1 * P1;

                    cv::Mat P2(3, 4, CV_64F);
                    outputRelRot.copyTo(P2(cv::Rect(0, 0, 3, 3)));
                    outputRelTrans.copyTo(P2(cv::Rect(3, 0, 1, 3)));
                    P2 = K2 * P2;

                    cv::Mat outputp4d;
                    cv::triangulatePoints(P1, P2, p2d1, p2d2, outputp4d);

                    for (size_t i = 0; i < matches.size(); ++i)
                    {
                        const double w = outputp4d.at<float>(3, i); // implicit

                        if (std::abs(w) < 1e-10) continue;
                        if (inlierMask.at<uchar>(i) == 0) continue;

                        sfm::data::Landmark landmark;

                        landmark.xyz[0] = outputp4d.at<float>(0, i) / w;
                        landmark.xyz[1] = outputp4d.at<float>(1, i) / w;
                        landmark.xyz[2] = outputp4d.at<float>(2, i) / w;

                        //landmark.id = localLandmarks[i].id;
                        landmark.id = static_cast<sfm::data::LandmarkId>(i);

                        //landmark.observations = localLandmarks[i].observations;
                        sfm::data::Observation obs0 = { node.Id, static_cast<sfm::data::FeatureId>(matches[i].queryIdx)}; // { viewId, featureId }
                        sfm::data::Observation obs1 = { edge.Target, static_cast<sfm::data::FeatureId>(matches[i].trainIdx)};

                        landmark.observations.push_back(obs0);
                        landmark.observations.push_back(obs1);

                        triangulatedLandmarks.push_back(landmark);
                    }

                    std::cout << "Triangulated: " << triangulatedLandmarks.size() << " 3D points\n";

                    sortFeats(fromFeatures, toFeatures, triangulatedLandmarks, featsFrom, featsTo, featsCommon); // HINT0 here featsCommon could store indices from triangulatedLandmarks

                    joinedFeats.addSingles(node.Id, featsFrom);
                    joinedFeats.addSingles(edge.Target, featsTo);
                    joinedFeats.addFirstLandmarks(node.Id, edge.Target, featsCommon); // HINT0 here those indices could be passed to joinedFeats
                }
                else {
                    Timer t1("Feature Matching");
                    std::vector<std::vector<cv::DMatch>> matches;

                    for (const auto& joinedFeatsPerCam : joinedFeats.singles) {
                        sfm::data::CameraId joinedCamId = joinedFeatsPerCam.first;
                        std::vector<cv::DMatch> partialMatches = matcher_.Match(project.features[joinedCamId], toFeatures, node.Id, edge.Target);
                        matches.push_back(partialMatches);
                    }

                    t1.Stop();

                    joinedFeats.mergeView(edge.Target, matches);

                    // update triangulatedLandmark with observations from new cam << yeah this is getting messy, it would be cool to have a single unified container for everything
                    for (auto& tlm : triangulatedLandmarks) {
                        // so, what is the connection between triangulatedLandmarks and joinedFeats ?
                        // they share the order in vectors/maps but thats not a strong connection

                        bool wait4 = 0;
                    }

                    // use PnP to estimate new camera pose from landmarks

                    cv::Mat estimatedRotationVec, estimatedTranslation, pnpInliers;

                    {
                        std::vector<cv::Point3d> objectPoints;
                        std::vector<cv::Point2d> imagePoints;

                        cv::Mat edgeK = buildCameraMatrixFromFocalRatio(project.images[edge.Target].width, project.images[edge.Target].height, 1.0);

                        for (const auto& lm : triangulatedLandmarks) {

                            for (const auto& obs : lm.observations) {

                                if (obs.viewId == edge.Target) {

                                    cv::Point3d p3d(lm.xyz[0], lm.xyz[1], lm.xyz[2]);

                                    sfm::data::FeatureId fId = obs.featureId;

                                    cv::KeyPoint kp = project.features.at(edge.Target).keypoints[static_cast<int>(fId)]; // at() will throw an error if View is not found. lets keep it that way for now

                                    cv::Point2d p2d(kp.pt.x, kp.pt.y);

                                    objectPoints.push_back(p3d);
                                    imagePoints.push_back(p2d);

                                    break;
                                }
                            }
                        }

                        cv::solvePnPRansac(
                            objectPoints,
                            imagePoints,
                            edgeK,
                            NULL,
                            estimatedRotationVec,
                            estimatedTranslation,
                            pnpInliers);

                        bool wait3 = 1;

                    }

                    // triangulate from JoinedFeats and add to triangulatedLandmarks
                    // not implemented yet

                    // BA (BA inside the reconstruction loop should be a simple version with fx = fy, single K and no distortions)
                    // not implemented yet

                    std::cout << "Found: " << matches.size() << " raw matches\n";
                }

                std::string outputFileName = "dbg\\output_points_" + std::to_string(node.Id) + "_" + std::to_string(edge.Target) + ".xyz";
                savePointsToXYZ(outputFileName, triangulatedLandmarks);
                ctr++;
            }
        }

        bool wait1 = 1;
    }
}
*/