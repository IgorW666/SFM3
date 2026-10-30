#pragma once

// this should actuall be called mainwindow

#include <QtWidgets/QMainWindow>
#include <sfm/app/SfmApp.h>

QT_BEGIN_NAMESPACE
namespace Ui { class SFM3Class; };
QT_END_NAMESPACE

class SFM3 : public QMainWindow
{
    Q_OBJECT

public:
    explicit SFM3(sfm::app::SfMApplication& app, QWidget* parent = nullptr);

private:
    sfm::app::SfMApplication& m_application; // store reference since ctor takes a reference
    QTabWidget* m_tabs{};
};





/*class SFM3 : public QMainWindow
{
    Q_OBJECT

public:
    SFM3(QWidget *parent = nullptr);    

private:	
    QTabWidget* m_tabs;
	SfMApp m_app; // SFM3 owns SfMApp, SfMApp owns Project, PipelineContext references Project
};*/

//#include "ui_SFM3.h" // to jest generowane przez Qt Designer, nie uzywac
//Ui::SFM3Class *ui; // to tez jest generowane przez Qt Designer, nie uzywac