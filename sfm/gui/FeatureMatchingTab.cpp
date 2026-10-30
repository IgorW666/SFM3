//#include "stdafx.h"

#include <sfm/gui/FeatureMatchingTab.h>

#include <QPushButton>
#include <QVBoxLayout>

// DEPRECATED: "Feature Matching Tab" and "Image Matching Tab" are now combined into a single "Sparse Reconstruction Tab"

FeatureMatchingTab::FeatureMatchingTab(sfm::app::SfMApplication& app, QWidget* parent) :
m_application(app), QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* matchButton = new QPushButton("Match Features");

    layout->addWidget(matchButton);
    layout->addStretch();
}




