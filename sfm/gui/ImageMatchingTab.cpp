#include "stdafx.h"

#include <sfm/gui/ImageMatchingTab.h>

#include <QPushButton>
#include <QVBoxLayout>

ImageMatchingTab::ImageMatchingTab(QWidget* parent)
    : QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* importButton = new QPushButton("Import Images");

    layout->addWidget(importButton);
    layout->addStretch();
}