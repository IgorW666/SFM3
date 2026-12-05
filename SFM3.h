#pragma once

// this should actuall be called mainwindow

#include <QtWidgets/QMainWindow>
#include <sfm/app/SfmApp.h>
#include <memory>

QT_BEGIN_NAMESPACE
namespace Ui { class SFM3Class; };
QT_END_NAMESPACE

class SFM3 : public QMainWindow
{
    Q_OBJECT

public:
    explicit SFM3(QWidget* parent = nullptr);
    ~SFM3();

private:
    std::unique_ptr<sfm::app::SfMApplication> m_application;
    class QTabWidget* m_tabs{};
};