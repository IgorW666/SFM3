#include "stdafx.h"
#include "SFM3.h"

#include <QTabWidget>

#include <sfm/gui/ImagesTab.h>
#include <sfm/gui/FeaturesTab.h>
#include <sfm/gui/ImageMatchingTab.h>
#include <sfm/gui/FeatureMatchingTab.h>


SFM3::SFM3(sfm::app::SfMApplication& app , QWidget* parent)
    : QMainWindow(parent),
	m_application(app)
{
    m_tabs = new QTabWidget(this);

    // PAMIETAJ ZEBY USTAWIC KOMPILACJE PRZEZ MOC W HEADERACH !!!

    m_tabs->addTab(new ImagesTab(m_application), "Images");
	m_tabs->addTab(new FeaturesTab(m_application), "Features");
	m_tabs->addTab(new ImageMatchingTab(m_application), "Image Matching");
	//m_tabs->addTab(new FeatureMatchingTab(m_application), "Feature Matching");

    setCentralWidget(m_tabs);

    resize(1600, 900);
}