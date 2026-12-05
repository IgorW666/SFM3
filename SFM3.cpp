//#include "stdafx.h"
#include "SFM3.h"

#include <QTabWidget>

#include <sfm/gui/ImagesTab.h>
#include <sfm/gui/FeaturesTab.h>
#include <sfm/gui/SparseReconstructionTab.h>


SFM3::SFM3(QWidget* parent)
    : QMainWindow(parent),
    m_application(std::make_unique<sfm::app::SfMApplication>(this))
{
    m_tabs = new QTabWidget(this);

    // REMEMBER TO SET COMPILERS TO MOC IN THE HEADERS !!!

    m_tabs->addTab(new ImagesTab(*m_application, m_tabs), "Images");
    m_tabs->addTab(new FeaturesTab(*m_application, m_tabs), "Features");
    m_tabs->addTab(new SparseReconstructionTab(*m_application, m_tabs), "Sparse Reconstruction");

    setCentralWidget(m_tabs);

    resize(900, 600);
}

SFM3::~SFM3()
{
    // m_application will be destroyed automatically via unique_ptr
}