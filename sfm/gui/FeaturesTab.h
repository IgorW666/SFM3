#pragma once

#include <QWidget>

#include <sfm/app/SfmApp.h>

class QComboBox;
class QCheckBox;
class QSpinBox;
class QListWidget;
class QPushButton;
class QProgressBar;

class FeaturesTab : public QWidget
{
    Q_OBJECT

public:
    explicit FeaturesTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);

    void RefreshViewList();

private slots:
    void OnExtractBtnClicked();    
    void OnExtractFinished(const QString& operationName);
    void OnExtractFailed(const QString& operationName, const QString& error);

    void OnMaxFeatsCheckboxStateChanged();

private:
    sfm::app::SfMApplication& m_application;

    QWidget* m_sidebar = nullptr;
    QWidget* m_displayArea = nullptr;
    QWidget* m_bottomPanel = nullptr;

    QComboBox* m_descTypeComboBox = nullptr;
    QComboBox* m_featDensityComboBox = nullptr;
    QComboBox* m_imageFilterComboBox = nullptr;

    QListWidget* m_viewList = nullptr;

    QPushButton* m_extractFeaturesButton = nullptr;
    QProgressBar* m_progressBar = nullptr;

    QCheckBox* m_maxFeatsCheckBox = nullptr;
    QSpinBox* m_maxFeatsSpinBox = nullptr;
};