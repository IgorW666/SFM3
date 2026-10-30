#pragma once

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QHBoxLayout>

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

    QWidget* m_sidebar = nullptr;
    QWidget* m_displayArea = nullptr;
    QWidget* m_bottomPanel = nullptr;

    QComboBox* m_descTypeComboBox = nullptr;
    QComboBox* m_featDensityComboBox = nullptr;
	QComboBox* m_imageFilterComboBox = nullptr;

    QListWidget* m_viewList = nullptr;

    QPushButton* m_extractFeaturesButton = nullptr;
};