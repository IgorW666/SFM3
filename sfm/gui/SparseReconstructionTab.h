#pragma once

#include <QWidget>

#include <sfm/app/SfmApp.h>

class QPushButton;
class QProgressBar;
class QComboBox;

// new tab for sparse reconstruction, replacing the old "Image Matching" and "Feature Matching" tabs

class SparseReconstructionTab : public QWidget
{
    Q_OBJECT

public:
    explicit SparseReconstructionTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);

private slots:
    void onReconstructButtonClicked();
    void OnReconstructFinished(const QString& operationName);
    void OnReconstructFailed(const QString& operationName, const QString& error);

private:
    QPushButton* m_sparseReconstructionButton = nullptr;
    QProgressBar* m_progressBar = nullptr;
    QComboBox* m_matchTypeComboBox = nullptr;
    sfm::app::SfMApplication& m_application;
};