#include <sfm/algorithm/SaliencyThresholdMaker.h>

#include <opencv2/imgproc.hpp>
#include <iostream>

cv::Mat sfm::algorithm::SaliencyThresholdMaker::Make(const cv::Mat& saliencyImage, const SaliencyThresholdParams& params)
{    
	//cv::Mat mask;
	//cv::threshold(saliencyImage, mask, params.threshold, 255.0, cv::THRESH_BINARY);
	//cv::Size oriSize = {params.parentImgWidth, params.parentImgHeight};

	//if (oriSize != saliencyImage.size()) { // i hope cv::size has == operator
	//	cv::resize(mask, mask, oriSize);
	//}

	// resize first, threshold second !!!
	cv::Mat mask, saliencyOriSize;

	cv::Size oriSize = { params.parentImgWidth, params.parentImgHeight };

	if (oriSize == saliencyImage.size()) {
		saliencyOriSize = saliencyImage.clone();
	}
	else {
		//cv::resize(saliencyImage, saliencyOriSize, oriSize, 0.0, 0.0, cv::INTER_CUBIC); // jagged edges
		//cv::GaussianBlur(saliencyOriSize, saliencyOriSize, cv::Size(5, 5), 0.0);
		//cv::resize(saliencyImage, saliencyOriSize, oriSize, 0.0, 0.0, cv::INTER_LINEAR);  // spiky edges
		cv::resize(saliencyImage, saliencyOriSize, oriSize, 0.0, 0.0, cv::INTER_NEAREST);
		cv::GaussianBlur(saliencyOriSize, saliencyOriSize, cv::Size(5, 5), 0.0);
	}

	cv::threshold(saliencyOriSize, mask, params.threshold, 255.0, cv::THRESH_BINARY);

	return mask;
}
