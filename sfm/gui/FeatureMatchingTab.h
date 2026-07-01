#pragma once

#include <QWidget>

#include <sfm/app/SfmApp.h>

class FeatureMatchingTab : public QWidget
{
    Q_OBJECT

public:

    explicit FeatureMatchingTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);
    
private:

    sfm::app::SfMApplication& m_application;

};