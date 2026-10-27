#include "stdafx.h"
#include "SFM3.h"
#include <QtWidgets/QApplication>

#include <sfm/pipeline/PipelineContext.h>
#include <sfm/pipeline/LoadImagesNode.h>
#include <sfm/pipeline/FeatureExtractionNode.h>
#include <sfm/algorithm/SiftFeatureExtractor.h>

// tech details and architecture overview in AppMap.txt (or AppMapExtract.txt)

// TODO:
// - masking via u2net (cv::dnn cpu)
// - QTCore for thread menagement and event loop

int main(int argc, char *argv[])
{    
    // pipeline call
    // sfm::pipeline::PipelineContext context;
    // sfm::pipeline::LoadImagesNode loadImages("D:/DANE/DATASETY/crazyhorse");
    // sfm::algorithms::SiftFeatureExtractor extractor;
    // sfm::pipeline::FeatureExtractionNode featureNode(extractor);
    // loadImages.Execute(context);
    // featureNode.Execute(context);
    // data available at:
    // auto images = context.Project().images;
    // auto features = context.Project().features;    

    { // launch window
        QApplication app(argc, argv);
        sfm::app::SfMApplication sfmApp;
        SFM3 window(sfmApp);
        window.show();
        return app.exec();
    }    
}

