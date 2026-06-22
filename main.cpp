#include "stdafx.h"
#include "SFM3.h"
#include <QtWidgets/QApplication>

//#include "sfm/include/sfm/pipeline/PipelineContext.h"
//#include "sfm/include/sfm/pipeline/LoadImagesNode.h"
//#include "sfm/include/sfm/pipeline/FeatureExtractionNode.h"
//#include "sfm/include/sfm/pipeline/SiftFeatureExtractor.h"

#include <sfm/pipeline/PipelineContext.h>
#include <sfm/pipeline/LoadImagesNode.h>
#include <sfm/pipeline/FeatureExtractionNode.h>
#include <sfm/algorithm/SiftFeatureExtractor.h>

// Informacje techniczne w AppMap.txt

int main(int argc, char *argv[])
{    
    // wywolanie pipeline'u
    //sfm::pipeline::PipelineContext context;
    //sfm::pipeline::LoadImagesNode loadImages("D:/DANE/DATASETY/crazyhorse");
    //sfm::algorithms::SiftFeatureExtractor extractor;
    //sfm::pipeline::FeatureExtractionNode featureNode(extractor);
    //loadImages.Execute(context);
    //featureNode.Execute(context);
    // dane dostepne pod:
    //auto images = context.Project().images;
    //auto features = context.Project().features;    

    { // odpal okno
        QApplication app(argc, argv);
        sfm::app::SfMApp sfmApp;
        SFM3 window(sfmApp);
        window.show();
        return app.exec();
    }    
}

