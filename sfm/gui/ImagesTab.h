#pragma once

#include <QWidget>
#include <QList>
#include <QUrl> // ??

#include <vector>
#include <filesystem>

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
    explicit ImagesTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);

private slots:
    void OnImportClicked();
    void OnImageSelectionChanged();
	void OnRemoveClicked();
	void OnMaskClicked();    

private:
    void RefreshImageList();
    std::vector<std::filesystem::path> CollectImages(const QList<QUrl>& urls);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    QListWidget* m_imageList{};
    QLabel* m_previewLabel{};

    QPushButton* m_importButton{};
    QPushButton* m_removeButton{};
    QPushButton* m_maskButton{};
    //QPushButton* m_exportButton{};

    QVBoxLayout* m_mainLayout{};
    QHBoxLayout* m_contentLayout{};
    QHBoxLayout* m_buttonLayout{};

    sfm::app::SfMApplication& m_application;

private:
    std::vector<sfm::data::ImageId> m_imageIdsInDisplayOrder;
};
