#pragma once

#include <QWidget>

#include <sfm/app/SfmApp.h>

class ImageMatchingTab : public QWidget
{
    Q_OBJECT

public:
    explicit ImageMatchingTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);

private:
    sfm::app::SfMApplication& m_application;
};