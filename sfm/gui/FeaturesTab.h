#pragma once

#include <QWidget>

#include <sfm/app/SfmApp.h>

class FeaturesTab : public QWidget
{
    Q_OBJECT

public:
    explicit FeaturesTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);
    
	void RefreshViewList();


private slots:
    void OnExtractBtnClicked();

private:
    sfm::app::SfMApplication& m_application;

    // Regions (important)
    QWidget* m_sidebar = nullptr;
    QWidget* m_displayArea = nullptr;
    QWidget* m_bottomPanel = nullptr;

    // Sidebar controls
    QComboBox* m_descTypeComboBox = nullptr;
    QComboBox* m_featDensityComboBox = nullptr;
	QComboBox* m_imageFilterComboBox = nullptr;

    // Display
    QListWidget* m_viewList = nullptr;

    // Bottom controls
    QPushButton* m_extractFeaturesButton = nullptr;
};