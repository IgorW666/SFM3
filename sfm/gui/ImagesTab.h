#pragma once

#include <QWidget>

#include <sfm/app/SfmApp.h>

class ImagesTab : public QWidget
{
    Q_OBJECT

public:
    explicit ImagesTab(sfm::app::SfMApp& app, QWidget* parent = nullptr);

private: // ptrs

    QListWidget* m_imageList{};
    QLabel* m_previewLabel{};

    QPushButton* m_importButton{};
    QPushButton* m_removeButton{};
	QPushButton* m_maskButton{};
	QPushButton* m_exportButton{};

	QVBoxLayout* m_mainLayout{};
	QHBoxLayout* m_contentLayout{};
	QHBoxLayout* m_buttonLayout{};

private: // ref
    sfm::app::SfMApp& m_application;
};
