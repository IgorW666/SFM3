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

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    SFM3 window; // thats weird
    window.show();
    return app.exec();   
}

