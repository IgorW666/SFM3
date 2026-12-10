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
class QProgressBar;
class QSlider;

class ImagesTab : public QWidget
{
    Q_OBJECT

public:
    explicit ImagesTab(sfm::app::SfMApplication& app, QWidget* parent = nullptr);

private slots:
    
    void OnImageSelectionChanged();

    void OnRemoveClicked();

    void OnMaskClicked();
    void OnMaskFinished(const QString& operationName);
    void OnMaskFailed(const QString& operationName, const QString& error);

    void OnImportClicked();
    void OnImportFinished(const QString& operationName);
    void OnImportFailed(const QString& operationName, const QString& error);

    void OnSliderValueChanged();

private:
    void RefreshImageList();
    std::vector<std::filesystem::path> CollectImages(const QList<QUrl>& urls);
    void RefreshImageMaskPreview(); // for currently displayed image

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    QListWidget* m_imageList{};
    QLabel* m_previewLabel{};

    QPushButton* m_importButton{};
    QPushButton* m_removeButton{};
    QPushButton* m_maskButton{};
    QSlider* m_maskThreshSlider{};
    QProgressBar* m_progressBar{};
    //QPushButton* m_exportButton{};

    QVBoxLayout* m_mainLayout{};
    QHBoxLayout* m_contentLayout{};
    QHBoxLayout* m_buttonLayout{};
    QHBoxLayout* m_maskThreshLayout{};

    sfm::app::SfMApplication& m_application;

private:
    std::vector<sfm::data::ImageId> m_imageIdsInDisplayOrder;
};