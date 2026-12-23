#include "SFM3.h"
#include <QtWidgets/QApplication>

#include <sfm/pipeline/PipelineContext.h>
#include <sfm/pipeline/LoadImagesNode.h>
#include <sfm/pipeline/FeatureExtractionNode.h>
#include <sfm/algorithm/SiftFeatureExtractor.h>

// tech details and architecture overview in AppMap.txt (or AppMapExtract.txt)

// TODO:
// - masking via u2net (cv::dnn cpu)                      DONE
// - QTCore for thread menagement and event loop          DONE(ish)

int main(int argc, char* argv[])
{
    // this is a workaround for VTK. vcpkg installs qt-opencv plugins for QT 6.11.2 while im using 6.8.3
    // to make it work i have to cross-link dlls (code below)
    // the rest of this workaround is in the project properties (environment>debuggin)
    // for future-me: if you change computers just don't install qt plugin for opencv
    // use opencv 4.14 + QT 6.8.3 + stand-alone vtk install
    // QCoreApplication::addLibraryPath("C:/dev/vcpkg/installed/x64-windows/debug/Qt6/plugins");    
    // QCoreApplication::addLibraryPath("C:/dev/vcpkg/installed/x64-windows/Qt6/plugins");    

    QApplication app(argc, argv);
    SFM3 window; // thats weird
    window.show();
    return app.exec();   
}

