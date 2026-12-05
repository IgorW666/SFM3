/*//#include "stdafx.h"

#include <sfm/gui/ImageMatchingTab.h>

#include <QPushButton>
#include <QVBoxLayout>
#include <QComboBox>

// DEPRECATED: "Feature Matching Tab" and "Image Matching Tab" are now combined into a single "Sparse Reconstruction Tab"

ImageMatchingTab::ImageMatchingTab(sfm::app::SfMApplication& app, QWidget* parent) :
    m_application(app),
    QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

	auto* matchTypeComboBox = new QComboBox(this);

	matchTypeComboBox->addItem("Sequence");          // no matching
	matchTypeComboBox->addItem("Brute Force");       // via Feature Matching
	matchTypeComboBox->addItem("Neural");            // via Neural Network
	matchTypeComboBox->addItem("Incremental SFM");   // via Incremental Structure from Motion

    auto* matchButton = new QPushButton("Match Images");
	
	layout->addWidget(matchTypeComboBox);
    layout->addWidget(matchButton);	
    layout->addStretch();
}*/