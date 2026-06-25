#include "stdafx.h"

#include <sfm/gui/ImageMatchingTab.h>

#include <QPushButton>
#include <QVBoxLayout>

ImageMatchingTab::ImageMatchingTab(sfm::app::SfMApplication& app, QWidget* parent) :
    m_application(app),
    QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    auto* sequenceButton = new QPushButton("Match Sequential");
	auto* treeButton = new QPushButton("Match Tree");

    layout->addWidget(sequenceButton);
    layout->addStretch();
}