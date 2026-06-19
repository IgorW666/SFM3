#include "stdafx.h"
#include "SFM3.h"

#include <QTabWidget>

#include <sfm/gui/ImagesTab.h>
#include <sfm/gui/FeaturesTab.h>
#include <sfm/gui/ImageMatchingTab.h>
#include <sfm/gui/FeatureMatchingTab.h>


SFM3::SFM3(QWidget* parent)
    : QMainWindow(parent)
{
    m_tabs = new QTabWidget(this);

    // PAMIETAJ ZEBY USTAWIC KOMPILACJE PRZEZ MOC W HEADERACH !!!
    m_tabs->addTab(new ImagesTab(m_app), "Images");
	m_tabs->addTab(new FeaturesTab(m_app), "Features");
	m_tabs->addTab(new ImageMatchingTab(m_app), "Image Matching");
	m_tabs->addTab(new FeatureMatchingTab(m_app), "Feature Matching");

    setCentralWidget(m_tabs);

    resize(1600, 900);
}