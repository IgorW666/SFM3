#include "stdafx.h"

#include <sfm/gui/ImagesTab.h>

#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>

ImagesTab::ImagesTab(sfm::app::SfMApp& app, QWidget* parent) :
    QWidget(parent),
	m_application(app)
{
    // Main vertical layout
    m_mainLayout = new QVBoxLayout(this);

    // Upper area
    m_contentLayout = new QHBoxLayout();

    // Image list
    m_imageList = new QListWidget();
    m_imageList->setMinimumWidth(200);

    // Preview area
    m_previewLabel = new QLabel("Image Preview");
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setMinimumSize(400, 300);
    m_previewLabel->setFrameStyle(QFrame::Box);

    m_contentLayout->addWidget(m_imageList);
    m_contentLayout->addWidget(m_previewLabel, 1); // stretch factor

    // Button row
    m_buttonLayout = new QHBoxLayout();
    m_importButton = new QPushButton("Import");
    m_removeButton = new QPushButton("Remove");
    m_maskButton = new QPushButton("Mask");
    m_exportButton = new QPushButton("Export");

    m_buttonLayout->addWidget(m_importButton);
    m_buttonLayout->addWidget(m_removeButton);
    m_buttonLayout->addWidget(m_maskButton);
    m_buttonLayout->addWidget(m_exportButton);
    m_buttonLayout->addStretch();

    // Assemble everything
    m_mainLayout->addLayout(m_contentLayout);
    m_mainLayout->addLayout(m_buttonLayout);
}