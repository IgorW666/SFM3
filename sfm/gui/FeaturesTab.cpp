#include "stdafx.h"

#include <sfm/gui/FeaturesTab.h>

#include <QPushButton>
#include <QVBoxLayout>

FeaturesTab::FeaturesTab(sfm::app::SfMApplication& app, QWidget* parent) : 
	m_application(app),
    QWidget(parent)
{

    auto* mainLayout = new QVBoxLayout(this);

    auto* topLayout = new QHBoxLayout;

    m_sidebar = new QWidget(this);
    auto* sidebarLayout = new QVBoxLayout(m_sidebar);

    m_descTypeComboBox = new QComboBox(m_sidebar);
    m_featDensityComboBox = new QComboBox(m_sidebar);

	auto* descTypeLabel = new QLabel("Descriptor Type:", m_sidebar);
	auto* featDensityLabel = new QLabel("Feature Density:", m_sidebar);
    
    sidebarLayout->addWidget(descTypeLabel);
    sidebarLayout->addWidget(m_descTypeComboBox);
	sidebarLayout->addWidget(featDensityLabel);
    sidebarLayout->addWidget(m_featDensityComboBox);

    sidebarLayout->addStretch();

    m_displayArea = new QWidget(this);
    auto* displayLayout = new QVBoxLayout(m_displayArea);

    m_viewList = new QListWidget(m_displayArea);
    displayLayout->addWidget(m_viewList);

    topLayout->addWidget(m_sidebar);
    topLayout->addWidget(m_displayArea);

    m_bottomPanel = new QWidget(this);
    auto* bottomLayout = new QHBoxLayout(m_bottomPanel);

    m_extractFeaturesButton = new QPushButton("Extract", m_bottomPanel);
    bottomLayout->addWidget(m_extractFeaturesButton);

    bottomLayout->addStretch();

    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(m_bottomPanel);

	connect(m_extractFeaturesButton, &QPushButton::clicked, this, &FeaturesTab::OnExtractBtnClicked);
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
	m_application.ExtractFeatures();
	RefreshViewList();
}
