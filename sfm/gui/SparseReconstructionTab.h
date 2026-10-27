#pragma once

#include <QWidget>

#include <sfm/app/SfmApp.h>

// new tab for sparse reconstruction, replacing the old "Image Matching" and "Feature Matching" tabs

class SparseReconstructionTab : public QWidget
{
    Q_OBJECT

public:
    explicit SparseReconstructionTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);

private:
    sfm::app::SfMApplication& m_application;
};