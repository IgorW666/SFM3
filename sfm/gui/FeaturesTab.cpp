#include "stdafx.h"

#include <sfm/gui/FeaturesTab.h>

#include <QPushButton>
#include <QVBoxLayout>

FeaturesTab::FeaturesTab(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* importButton = new QPushButton("Import Images");

    layout->addWidget(importButton);
    layout->addStretch();
}

