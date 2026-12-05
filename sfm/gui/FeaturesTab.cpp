//#include "stdafx.h"

#include <sfm/gui/FeaturesTab.h>

#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QCheckBox>
#include <QSpinBox>
#include <QProgressBar>

#include <iostream>

FeaturesTab::FeaturesTab(sfm::app::SfMApplication& app, QWidget* parent) :
    m_application(app),
    QWidget(parent)
{
    // main layout (vertical: left column + right column)
    auto* mainLayout = new QVBoxLayout(this);

    // top: horizontal layout for sidebar and display area
    auto* topLayout = new QHBoxLayout();

    // sidebar for controls
    m_sidebar = new QWidget();
    auto* sidebarLayout = new QVBoxLayout(m_sidebar);

    auto* descTypeLabel = new QLabel("Descriptor Type:", m_sidebar);
    m_descTypeComboBox = new QComboBox(m_sidebar);
    m_descTypeComboBox->addItem("SIFT");
    //m_descTypeComboBox->addItem("AKAZE");

    auto* featDensityLabel = new QLabel("Feature Density:", m_sidebar);
    m_featDensityComboBox = new QComboBox(m_sidebar);
    m_featDensityComboBox->addItem("LOW");
    m_featDensityComboBox->addItem("MEDIUM");
    m_featDensityComboBox->addItem("HIGH");
    m_featDensityComboBox->addItem("DEFAULT");

    auto* imageFilterLabel = new QLabel("Image Filter:", m_sidebar);
    m_imageFilterComboBox = new QComboBox(m_sidebar);

    m_imageFilterComboBox->addItem("CLAHE");
    m_imageFilterComboBox->addItem("NONE");

    m_maxFeatsCheckBox = new QCheckBox("Max Features:", m_sidebar);
    m_maxFeatsSpinBox = new QSpinBox(m_sidebar);

    
    m_maxFeatsSpinBox->setEnabled(false);

    sidebarLayout->addWidget(descTypeLabel);
    sidebarLayout->addWidget(m_descTypeComboBox);
    sidebarLayout->addWidget(featDensityLabel);
    sidebarLayout->addWidget(m_featDensityComboBox);
    sidebarLayout->addWidget(imageFilterLabel);
    sidebarLayout->addWidget(m_imageFilterComboBox);
    sidebarLayout->addWidget(m_maxFeatsCheckBox);
    sidebarLayout->addWidget(m_maxFeatsSpinBox);
    sidebarLayout->addStretch();

    // display area
    m_displayArea = new QWidget();
    auto* displayLayout = new QVBoxLayout(m_displayArea);
    m_viewList = new QListWidget(m_displayArea);
    displayLayout->addWidget(new QLabel("Extracted Features:"));
    displayLayout->addWidget(m_viewList);

    // add sidebar and display to top layout
    topLayout->addWidget(m_sidebar, 1);
    topLayout->addWidget(m_displayArea, 2);

    // bottom panel with progress
    m_bottomPanel = new QWidget();
    auto* bottomLayout = new QVBoxLayout(m_bottomPanel);
    m_progressBar = new QProgressBar();
    m_progressBar->setVisible(false);
    m_progressBar->setRange(0, 0); // indeterminate progress
    m_extractFeaturesButton = new QPushButton("Extract");

    bottomLayout->addWidget(m_progressBar);
    bottomLayout->addWidget(m_extractFeaturesButton);

    m_extractFeaturesButton->setMaximumWidth(200);

    mainLayout->addLayout(topLayout, 1);
    mainLayout->addWidget(m_bottomPanel);

    connect(m_extractFeaturesButton, &QPushButton::clicked, this, &FeaturesTab::OnExtractBtnClicked);
    connect(m_maxFeatsCheckBox, &QCheckBox::checkStateChanged, this, &FeaturesTab::OnMaxFeatsCheckboxStateChanged);
    connect(&m_application, &sfm::app::SfMApplication::OperationFinished, this, &FeaturesTab::OnExtractFinished);
    connect(&m_application, &sfm::app::SfMApplication::OperationFailed, this, &FeaturesTab::OnExtractFailed);

    { // set defaults here
        m_featDensityComboBox->setCurrentIndex(3); // DEF
        m_maxFeatsSpinBox->setSingleStep(500);
        m_maxFeatsSpinBox->setRange(1, 1'000'000);
        m_maxFeatsSpinBox->setValue(10'000);
    }
}

void FeaturesTab::RefreshViewList()
{
    m_viewList->clear();

    for (const auto& [id, img] : m_application.Project().images)
    {
        const auto filename = std::filesystem::path(img.path).filename().string();

        auto& features = m_application.Project().features.at(id);

        int numFeatures = static_cast<int>(features.keypoints.size());

        QString itemText = QString("View ID: %1,      Filename: %2,      Features: %3").arg(id).arg(QString::fromStdString(filename)).arg(numFeatures);
        m_viewList->addItem(itemText);
    }
}

void FeaturesTab::OnExtractBtnClicked()
{
    int featDensity = m_featDensityComboBox->currentIndex();
    int maxFeats = m_maxFeatsCheckBox->isChecked() ? m_maxFeatsSpinBox->value() : -1;

    // progress bar
    m_progressBar->setVisible(true);
    m_extractFeaturesButton->setEnabled(false);

    m_application.ExtractFeaturesAsync(featDensity, maxFeats);
}

void FeaturesTab::OnExtractFinished(const QString& operationName)
{
    if (operationName != "ExtractFeatures")
    {
        return; // not our operation
    }

    m_progressBar->setVisible(false);
    m_extractFeaturesButton->setEnabled(true);

    RefreshViewList();
}

void FeaturesTab::OnExtractFailed(const QString& operationName, const QString& error)
{
    if (operationName != "ExtractFeatures")
    {
        return; // not our operation
    }

    m_progressBar->setVisible(false);
    m_extractFeaturesButton->setEnabled(true);

    std::cerr << "Feature extraction failed: " << error.toStdString() << '\n';
}

void FeaturesTab::OnMaxFeatsCheckboxStateChanged()
{
    m_maxFeatsSpinBox->setEnabled(m_maxFeatsCheckBox->isChecked());
}