#pragma once

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QSpinBox>

#include <sfm/app/SfmApp.h>

class FeaturesTab : public QWidget
{
    Q_OBJECT

public:
    explicit FeaturesTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);
    
	void RefreshViewList();

private slots:
    void OnExtractBtnClicked();
    void OnMaxFeatsCheckboxStateChanged();

private:
    sfm::app::SfMApplication& m_application;

    QWidget* m_sidebar = nullptr;
    QWidget* m_displayArea = nullptr;
    QWidget* m_bottomPanel = nullptr;

    QComboBox* m_descTypeComboBox = nullptr;
    QComboBox* m_featDensityComboBox = nullptr;
	QComboBox* m_imageFilterComboBox = nullptr;

    QCheckBox* m_maxFeatsCheckBox = nullptr;
    QSpinBox* m_maxFeatsSpinBox = nullptr;

    QListWidget* m_viewList = nullptr;

    QPushButton* m_extractFeaturesButton = nullptr;
};