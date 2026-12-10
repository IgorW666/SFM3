//#include "stdafx.h"

#include <sfm/gui/SparseReconstructionTab.h>

#include <QPushButton>
#include <QVBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QProgressBar>

#include <iostream>

SparseReconstructionTab::SparseReconstructionTab(sfm::app::SfMApplication& app, QWidget* parent) :
    m_application(app),
    QWidget(parent)
{
    auto* layout = new QVBoxLayout(this);

    m_matchTypeComboBox = new QComboBox(this);

    m_matchTypeComboBox->addItem("Sequence");          // no matching
    m_matchTypeComboBox->addItem("Brute Force");       // via Feature Matching
    m_matchTypeComboBox->addItem("Neural");            // via Neural Network
    m_matchTypeComboBox->addItem("Incremental SFM");   // via Incremental Structure from Motion

    auto* matchTypeLabel = new QLabel("Select Matching Type:", this);

    m_progressBar = new QProgressBar();
    m_progressBar->setVisible(false);
    m_progressBar->setRange(0, 0); // indeterminate progress

    m_sparseReconstructionButton = new QPushButton("Sparse Reconstruction");

    layout->addWidget(matchTypeLabel);
    layout->addWidget(m_matchTypeComboBox);
    layout->addStretch();
    layout->addWidget(m_progressBar);
    layout->addWidget(m_sparseReconstructionButton);

    // Connections
    connect(m_sparseReconstructionButton, &QPushButton::clicked, this, &SparseReconstructionTab::onReconstructButtonClicked);
    connect(&m_application, &sfm::app::SfMApplication::OperationFinished, this, &SparseReconstructionTab::OnReconstructFinished);
    connect(&m_application, &sfm::app::SfMApplication::OperationFailed, this, &SparseReconstructionTab::OnReconstructFailed);
}

void SparseReconstructionTab::onReconstructButtonClicked()
{
    // Show progress bar
    m_progressBar->setVisible(true);
    m_sparseReconstructionButton->setEnabled(false);
    m_matchTypeComboBox->setEnabled(false);

    // test for emergency feature extraction
    if (m_application.Project().features.empty()) {
        // this should fetch params from FeaturesTab
        m_application.ExtractFeaturesAsync(3); // 3 = DEF
    }

    m_application.SparseReconstructionAsync();
}

void SparseReconstructionTab::OnReconstructFinished(const QString& operationName)
{
    if (operationName != "SparseReconstruction")
    {
        return; // not our operation
    }

    m_progressBar->setVisible(false);
    m_sparseReconstructionButton->setEnabled(true);
    m_matchTypeComboBox->setEnabled(true);

    std::cout << "Sparse reconstruction completed successfully." << std::endl;
}

void SparseReconstructionTab::OnReconstructFailed(const QString& operationName, const QString& error)
{
    if (operationName != "SparseReconstruction")
    {
        return; // not our operation
    }

    m_progressBar->setVisible(false);
    m_sparseReconstructionButton->setEnabled(true);
    m_matchTypeComboBox->setEnabled(true);

    std::cerr << "Sparse reconstruction failed: " << error.toStdString() << '\n';
}