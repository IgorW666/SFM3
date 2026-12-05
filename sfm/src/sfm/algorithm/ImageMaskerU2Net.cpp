#include <sfm/algorithm/ImageMaskerU2Net.h>

// include for cv::dnn is in the header
#include <opencv2/imgproc.hpp>
#include <iostream>

sfm::algorithm::ImageMaskerU2Net::ImageMaskerU2Net() {
    net_ = cv::dnn::readNetFromONNX("resources/u2net.onnx");
    //net.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA);
    //net.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);
    //net_.setPreferableTarget(cv::dnn::DNN_TARGET_OPENCL);
    if (net_.empty()) {
        std::cout << "read model data failure...\n";
        return; // hmm, return in ctor?
    }
    else {
        std::cout << "U^2-Net onboard!\n";
    }
}

cv::Mat sfm::algorithm::ImageMaskerU2Net::Mask(const cv::Mat img, const ImageMaskingParams& params)
{    
    cv::Mat blob;
    cv::dnn::blobFromImage(img, blob, 1.0 / 255.0, cv::Size(320, 320), cv::Scalar(), true);
    net_.setInput(blob);
    cv::Mat out = net_.forward(net_.getUnconnectedOutLayersNames()[0]); // output 0
    cv::Mat saliency(cv::Size(out.size[2], out.size[3]), CV_32FC1, out.ptr<float>(0, 0));
    normalize(saliency, saliency, 0, 255, cv::NORM_MINMAX, CV_8U);
    cv::resize(saliency, saliency, img.size());
    return saliency;
}

/*void Data::U2NetMaskFeats(bool dbgShow, uchar thresh) {

    cv::dnn::Net net = cv::dnn::readNetFromONNX("D:/modele_onnx/u2net.onnx");

    //net.setPreferableBackend(cv::dnn::DNN_BACKEND_CUDA); // a no bo mam moduł dnn bez CUDY...
    //net.setPreferableTarget(cv::dnn::DNN_TARGET_CUDA);

    if (net.empty()) {
        printf("read model data failure...\n");
        return;
    }  

    double scale = 1500.0 / (double)nodeVec[0].imgSize.width;
    if ((double)nodeVec[0].imgSize.width < (double)nodeVec[0].imgSize.height) {
        scale = 800.0 / (double)nodeVec[0].imgSize.height;
    }

    std::cout << "U^2-Net onboard!\nmasking images...   ";

	const bool otsu = 1;

    for (int i = 0; i < nodeVec.size(); i++) {

        cv::Mat blob;       
        cv::dnn::blobFromImage(nodeVec[i].img, blob, 1.0 / 255.0, cv::Size(320, 320), cv::Scalar(), true); // 320x320 sztywno - w sumie dziwne bo u2net jest "full conv"
        net.setInput(blob);        
        cv::Mat out = net.forward(net.getUnconnectedOutLayersNames()[0]); // to bedzie output 0
        cv::Mat saliency(cv::Size(out.size[2], out.size[3]), CV_32FC1, out.ptr<float>(0, 0));
        normalize(saliency, saliency, 0, 255, cv::NORM_MINMAX, CV_8U);
        resize(saliency, saliency, nodeVec[i].img.size());
                
        // wymaga testow ale Otsu wyglada obiecujaco
		if (otsu) cv::threshold(saliency, saliency, static_cast<double>(thresh), 255, cv::THRESH_BINARY | cv::THRESH_OTSU);
        else cv::threshold(saliency, saliency, static_cast<double>(thresh), 255, cv::THRESH_BINARY);
        

        if (dbgShow) {
            cv::Mat masked;
            cv::copyTo(nodeVec[i].img, masked, saliency);
            cv::Mat scaled;
            if (0) {
                std::string oriName = std::filesystem::path(nodeVec[i].imgPth).filename().string(); // z rozszerzeniem
                std::string oriName_no_ext = std::filesystem::path(nodeVec[i].imgPth).stem().string(); // bez rozszerzenia                
                //cv::imwrite("C:/Users/iwsma/Desktop/meshroom_mask_test/mask/" + oriName_no_ext + ".png", saliency); // same maski
                //cv::imwrite("C:/Users/iwsma/Desktop/meshroom_mask_test/masked_imgs/" + oriName_no_ext + ".png", masked); // wymaskowane obrazy            
                cv::imwrite("C:/Users/iwsma/Desktop/test/" + oriName_no_ext + ".png", masked);
            }                   
            resize(masked, scaled, cv::Size(0, 0), scale, scale);
            cv::imshow("u2net", scaled);
            cv::waitKey(1);            
        }                
        nodeVec[i].mask = std::move(saliency);
    }

    cv::destroyAllWindows();
    
    std::cout << "done\n";
}*/