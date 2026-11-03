#include <sfm/pipeline/SparseReconstructionNode.h>
#include <sfm/pipeline/PipelineContext.h>
#include <sfm/project/Project.h>
#include <sfm/algorithm/Timer.h>

#include <opencv2/opencv.hpp> // temporary. heavy code should be moved to sfm::algorithm
#include <fstream>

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
            const uint32_t toId = static_cast<uint32_t>(lm.observations[1].featureId); // match.trainIdx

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
            for (int i = 0; i < featsCommon.size(); i++) {
                sfm::data::FeatureId& fromFt = featsCommon[i].first;
                sfm::data::FeatureId& toFt = featsCommon[i].second;
                // should also check if Id exisits in the spot. this would identify errors early on
                landmarks[lastGlobalId][fromCId] = fromFt;
                landmarks[lastGlobalId][toCId] = toFt;
                lastGlobalId++;
            }
        }

        // iterator insert(const_iterator pos, InputIt first, InputIt last);
        void addSingles(sfm::data::CameraId cId, std::vector<sfm::data::FeatureId>& featsById) {
            singles[cId].insert(singles[cId].end(), featsById.begin(), featsById.end());
        }

        std::unordered_map<GlobalLandmarkId ,std::unordered_map<sfm::data::CameraId, sfm::data::FeatureId>> landmarks;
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

        for (auto& node : viewGraph.GetNodes())
        {            
            auto& fromFeatures = project.features[node.Id];
			
            for (auto& edge : node.Neighbors)
            {                
                auto& toFeatures = project.features[edge.Target];                

                Timer t1("Feature Matching");
                // those should actually be just "Matches" but i don't want to create a separate struct just for 1 iteration
                auto localLandmarks = matcher_.Match(fromFeatures, toFeatures, node.Id, edge.Target);
                t1.Stop();

                std::cout << "Found: " << localLandmarks.size() << " raw matches\n";

                std::vector<cv::Point2f> p2d1, p2d2; // cv::Keypoint stores cv::Point2f
                
                p2d1.reserve(localLandmarks.size());
                p2d2.reserve(localLandmarks.size());

                for (const auto& landmark : localLandmarks)
                {
					// IMPLEMENT THE FIND LOGIC HERE !!!!
					data::FeatureId kp1Id = landmark.observations[0].featureId;
					data::FeatureId kp2Id = landmark.observations[1].featureId;

                    p2d1.push_back(fromFeatures.keypoints[kp1Id].pt);
                    p2d2.push_back(toFeatures.keypoints[kp2Id].pt);
                }

                // triangulate                
                cv::Mat K1 = buildCameraMatrixFromFocalRatio(project.images[node.Id].width, project.images[node.Id].height, 1.0);
                cv::Mat K2 = buildCameraMatrixFromFocalRatio(project.images[edge.Target].width, project.images[edge.Target].height, 1.0);
                cv::Mat zeroDist = cv::Mat::zeros(1, 5, CV_64F);

                if (localLandmarks.size() < 5) {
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

                std::vector<sfm::data::Landmark> triangulatedLandmarks;

                for (size_t i = 0; i < localLandmarks.size(); ++i)
                {
                    const double w = outputp4d.at<float>(3, i); // implicit

                    if (std::abs(w) < 1e-10) continue;
                    if (inlierMask.at<uchar>(i) == 0) continue;

					sfm::data::Landmark landmark;

					landmark.xyz[0] = outputp4d.at<float>(0, i) / w;
					landmark.xyz[1] = outputp4d.at<float>(1, i) / w;
					landmark.xyz[2] = outputp4d.at<float>(2, i) / w;

					landmark.id = localLandmarks[i].id;

                    landmark.observations = localLandmarks[i].observations;

                    triangulatedLandmarks.push_back(landmark);
                }

                std::cout << "Triangulated: " << triangulatedLandmarks.size() << " 3D points\n";

                std::vector<sfm::data::FeatureId> featsFrom, featsTo;
                std::vector<std::pair<sfm::data::FeatureId, sfm::data::FeatureId>> featsCommon;
                sortFeats(fromFeatures, toFeatures, triangulatedLandmarks, featsFrom, featsTo, featsCommon);               

                // copy first pair or join consecutive
                if (ctr == 0) {         
                    joinedFeats.addSingles(node.Id, featsFrom); 
                    joinedFeats.addSingles(edge.Target, featsTo);
                    joinedFeats.addFirstLandmarks(node.Id, edge.Target, featsCommon);             
                }
                else {
                    // joining needs to keep track of repetitons and reject duplicates
                    joinedFeats.addSingles(edge.Target, featsTo);

                    sfm::data::CameraId localCamFromId = node.Id;
                    sfm::data::CameraId localCamToId   = edge.Target;
                    
                    for (auto& jf : joinedFeats.landmarks) {

                        auto it = jf.second.find(localCamFromId); // check if the key exists BEFORE accessing it. otherwise it creates a zero value at the spot

                        if (it == jf.second.end()) {
                            continue;
                        }

                        sfm::data::FeatureId establishedFeatId = it->second;
                        for (auto& fc : featsCommon) {

                            sfm::data::FeatureId comparedFeatId = fc.first;
                            sfm::data::FeatureId extensionFeatId = fc.second;

                            if (establishedFeatId == comparedFeatId) {                                  
                                jf.second[localCamToId] = extensionFeatId; // if found, append it to joinedFeats.landmarks
                                break;
                            }                            
                        }                        
                    }                    
                }

				std::string outputFileName = "dbg\\output_points_" + std::to_string(node.Id) + "_" + std::to_string(edge.Target) + ".xyz";
				savePointsToXYZ(outputFileName, triangulatedLandmarks);          
                ctr++;
            }
		}   

        bool wait1 = 1;
    }
}

/*void SparseReconstructionNode::Execute(PipelineContext& context)
    {
        auto& project = context.Project();

		ViewGraph viewGraph; // temporary
        
		int ctr = 0;

        // construct viewgraph to represent pairs
        for (const auto& [id, image] : project.images)
        {
			viewGraph.AddNode(id);
			viewGraph.AddEdge(id, id+1, 0, 0.0f);
            ctr++;
            if (ctr == project.images.size() - 1) break;            
        }

        for (auto& node : viewGraph.GetNodes())
        {            
            auto& fromFeatures = project.features[node.Id];
			
            for (auto& edge : node.Neighbors)
            {                
                auto& toFeatures = project.features[edge.Target];
                
                auto landmarks = matcher_.Match(fromFeatures, toFeatures, node.Id, edge.Target);

                std::vector<cv::Point2f> p2d1, p2d2; // cv::Keypoint stores cv::Point2f
                
                p2d1.reserve(landmarks.size());
                p2d2.reserve(landmarks.size());

                for (const auto& landmark : landmarks)
                {                    
					// its a vector, so we need to find the correct observation for each image
					// IMPLEMENT THE FIND LOGIC HERE !!!!
					data::FeatureId kp1Id = landmark.observations[0].featureId;
					data::FeatureId kp2Id = landmark.observations[1].featureId;

                    p2d1.push_back(fromFeatures.keypoints[kp1Id].pt);
                    p2d2.push_back(toFeatures.keypoints[kp2Id].pt);
                }

                // triangulate                
                cv::Mat K1 = buildCameraMatrixFromFocalRatio(project.images[node.Id].width, project.images[node.Id].height, 1.0);
                cv::Mat K2 = buildCameraMatrixFromFocalRatio(project.images[edge.Target].width, project.images[edge.Target].height, 1.0);
                cv::Mat zeroDist = cv::Mat::zeros(1, 5, CV_64F);

                if (landmarks.size() < 5) {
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
                
                cv::Mat P1 = cv::Mat::eye(3, 4, CV_64F);
                P1 = K1 * P1;

                cv::Mat P2(3, 4, CV_64F);
                outputRelRot.copyTo(P2(cv::Rect(0, 0, 3, 3)));
                outputRelTrans.copyTo(P2(cv::Rect(3, 0, 1, 3)));
                P2 = K2 * P2;

                cv::Mat outputp4d;
                cv::triangulatePoints(P1, P2, p2d1, p2d2, outputp4d);

                std::vector<sfm::data::Landmark> triangulatedLandmarks;

                for (size_t i = 0; i < landmarks.size(); ++i)
                {
                    const double w = outputp4d.at<float>(3, i); // implicit

                    if (std::abs(w) < 1e-10) continue;
                    if (inlierMask.at<uchar>(i) == 0) continue;

					sfm::data::Landmark landmark;

					landmark.xyz[0] = outputp4d.at<float>(0, i) / w;
					landmark.xyz[1] = outputp4d.at<float>(1, i) / w;
					landmark.xyz[2] = outputp4d.at<float>(2, i) / w;

					landmark.id = landmarks[i].id;

                    triangulatedLandmarks.push_back(landmark);
                }

				std::string outputFileName = "dbg\\output_points_" + std::to_string(node.Id) + "_" + std::to_string(edge.Target) + ".xyz";
				savePointsToXYZ(outputFileName, triangulatedLandmarks);
                bool wait2 = 1;

				edge.InlierCount = inlierCount;
            }
		}        
    }*/