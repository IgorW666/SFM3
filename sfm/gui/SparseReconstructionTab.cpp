//#include "stdafx.h"

#include <sfm/gui/SparseReconstructionTab.h>

#include <QPushButton>
#include <QVBoxLayout>
#include <QComboBox>
#include <QLabel>

void SparseReconstructionTab::onReconstructButtonClicked() {
	m_application.SparseReconstruction();
}

SparseReconstructionTab::SparseReconstructionTab(sfm::app::SfMApplication& app, QWidget* parent) :
	m_application(app),
	QWidget(parent)
{
	auto* layout = new QVBoxLayout(this);

	auto* matchTypeComboBox = new QComboBox(this);

	matchTypeComboBox->addItem("Sequence");          // no matching
	matchTypeComboBox->addItem("Brute Force");       // via Feature Matching
	matchTypeComboBox->addItem("Neural");            // via Neural Network
	matchTypeComboBox->addItem("Incremental SFM");   // via Incremental Structure from Motion

	auto* matchTypeLabel = new QLabel("Select Matching Type:", this);

	m_sparseReconstructionButton = new QPushButton("Sparse Reconstruction");

	layout->addWidget(matchTypeLabel);
	layout->addWidget(matchTypeComboBox);
	layout->addStretch();
	layout->addWidget(m_sparseReconstructionButton);

	connect(m_sparseReconstructionButton, &QPushButton::clicked, this, &SparseReconstructionTab::onReconstructButtonClicked);
}