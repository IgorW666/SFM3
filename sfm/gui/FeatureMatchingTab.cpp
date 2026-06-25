#include "stdafx.h"

#include <sfm/gui/FeatureMatchingTab.h>

#include <QPushButton>
#include <QVBoxLayout>

FeatureMatchingTab::FeatureMatchingTab(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* importButton = new QPushButton("Import Images");

    layout->addWidget(importButton);
    layout->addStretch();
}




