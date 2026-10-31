#pragma once

#include <QWidget>
#include <QPushButton>

#include <sfm/app/SfmApp.h>

// new tab for sparse reconstruction, replacing the old "Image Matching" and "Feature Matching" tabs

class SparseReconstructionTab : public QWidget
{
    Q_OBJECT

private slots:
    void onReconstructButtonClicked();

public:
    explicit SparseReconstructionTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);

private:
    QPushButton* m_sparseReconstructionButton = nullptr;
    sfm::app::SfMApplication& m_application;
};