#pragma once

#include <QWidget>

#include <sfm/app/SfmApp.h>

class QListWidget;
class QLabel;
class QPushButton;
class QVBoxLayout;
class QHBoxLayout;

class ImagesTab : public QWidget
{
    Q_OBJECT

public:
    explicit ImagesTab(sfm::app::SfMApp& app, QWidget* parent = nullptr);

private slots:
    void OnImportClicked();
    void OnImageSelectionChanged();

private:
    void RefreshImageList();

private:
    QListWidget* m_imageList{};
    QLabel* m_previewLabel{};

    QPushButton* m_importButton{};
    QPushButton* m_removeButton{};
    QPushButton* m_maskButton{};
    QPushButton* m_exportButton{};

    QVBoxLayout* m_mainLayout{};
    QHBoxLayout* m_contentLayout{};
    QHBoxLayout* m_buttonLayout{};

    sfm::app::SfMApp& m_application;

private:
    std::vector<sfm::data::ImageId> m_imageIdsInDisplayOrder;
};


/*#pragma once

#include <QWidget>

#include <sfm/app/SfmApp.h>

class ImagesTab : public QWidget
{
    Q_OBJECT

public:
    explicit ImagesTab(sfm::app::SfMApp& app, QWidget* parent = nullptr);

    void OnImportClicked();

    void RefreshImageList();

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
};*/
