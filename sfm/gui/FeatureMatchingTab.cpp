#include "stdafx.h"

#include <sfm/gui/FeatureMatchingTab.h>

#include <QPushButton>
#include <QVBoxLayout>

FeatureMatchingTab::FeatureMatchingTab(sfm::app::SfMApplication& app, QWidget* parent) :
m_application(app),
QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* matchButton = new QPushButton("Match Features");

    layout->addWidget(matchButton);
    layout->addStretch();
}




