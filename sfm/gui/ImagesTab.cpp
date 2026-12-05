//#include "stdafx.h"

#include <sfm/gui/ImagesTab.h>

#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QMimeData>
#include <QDropEvent>
#include <QDragEnterEvent>
#include <QPixmap>
#include <QUrl>
#include <QProgressBar>
#include <QSlider>

#include <filesystem>
#include <algorithm>
#include <cctype>
#include <unordered_set>
#include <iostream>

ImagesTab::ImagesTab(sfm::app::SfMApplication& app, QWidget* parent) :
    QWidget(parent),
    m_application(app)
{
    m_mainLayout = new QVBoxLayout(this);

    m_contentLayout = new QHBoxLayout();

    m_imageList = new QListWidget();
    m_imageList->setMinimumWidth(200);

    m_previewLabel = new QLabel("Image Preview");
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setMinimumSize(400, 300);
    m_previewLabel->setFrameStyle(QFrame::Box);

    m_contentLayout->addWidget(m_imageList);
    m_contentLayout->addWidget(m_previewLabel, 1); // stretch factor

    m_buttonLayout = new QHBoxLayout();
    m_importButton = new QPushButton("Import");
    m_removeButton = new QPushButton("Remove");
    m_maskButton = new QPushButton("Mask");
    //m_exportButton = new QPushButton("Export");

    m_buttonLayout->addWidget(m_importButton);
    m_buttonLayout->addWidget(m_removeButton);
    m_buttonLayout->addWidget(m_maskButton);
    //m_buttonLayout->addWidget(m_exportButton);
    m_buttonLayout->addStretch();

    m_progressBar = new QProgressBar();
    m_progressBar->setVisible(false);
    m_progressBar->setRange(0, 0); // indeterminate progress

    m_maskThreshLayout = new QHBoxLayout();
    m_maskThreshSlider = new QSlider();
    m_maskThreshLayout->addWidget(m_maskThreshSlider);
    m_maskThreshSlider->setOrientation(Qt::Horizontal);
    m_maskThreshSlider->setRange(0, 255);
    m_maskThreshSlider->setValue(127);
    //m_maskThreshSlider->setEnabled(false);
    //m_maskThreshSlider->setVisible(false);

    m_mainLayout->addLayout(m_contentLayout);
    m_mainLayout->addLayout(m_buttonLayout);
    m_mainLayout->addLayout(m_maskThreshLayout);
    m_mainLayout->addWidget(m_progressBar);

    connect(m_importButton, &QPushButton::clicked, this, &ImagesTab::OnImportClicked);
    connect(m_maskButton, &QPushButton::clicked, this, &ImagesTab::OnMaskClicked);
    connect(m_removeButton, &QPushButton::clicked, this, &ImagesTab::OnRemoveClicked);
    connect(m_imageList, &QListWidget::currentRowChanged, this, &ImagesTab::OnImageSelectionChanged);

    connect(&m_application, &sfm::app::SfMApplication::OperationFinished, this, &ImagesTab::OnImportFinished);
    connect(&m_application, &sfm::app::SfMApplication::OperationFailed, this, &ImagesTab::OnImportFailed);

    connect(&m_application, &sfm::app::SfMApplication::OperationFinished, this, &ImagesTab::OnMaskFinished);
    connect(&m_application, &sfm::app::SfMApplication::OperationFailed, this, &ImagesTab::OnMaskFailed);

    setAcceptDrops(true);
}

void ImagesTab::OnImportClicked()
{
    const QString defaultDir = QString::fromStdString("D:/DANE/DATASETY");

    QString dir =
        QFileDialog::getExistingDirectory(
            this,
            "Select Image Directory",
            defaultDir);

    if (dir.isEmpty())
    {
        return;
    }

    // show progress bar and lock buttons
    m_progressBar->setVisible(true);
    m_importButton->setEnabled(false);
    m_maskButton->setEnabled(false);
    m_removeButton->setEnabled(false);

    // ImportImagesAsync expects std::vector<std::filesystem::path>
    std::vector<std::filesystem::path> paths;
    paths.push_back(std::filesystem::path(dir.toStdString()));
    m_application.ImportImagesAsync(paths);
}

void ImagesTab::OnImportFinished(const QString& operationName)
{
    if (operationName != "ImportImages")
    {
        return; // not our operation
    }

    m_progressBar->setVisible(false);
    m_importButton->setEnabled(true);    
    m_maskButton->setEnabled(true);
    m_removeButton->setEnabled(true);

    RefreshImageList();
}

void ImagesTab::OnImportFailed(const QString& operationName, const QString& error)
{
    if (operationName != "ImportImages")
    {
        return; // not our operation
    }

    m_progressBar->setVisible(false);
    m_importButton->setEnabled(true);
    m_maskButton->setEnabled(true);
    m_removeButton->setEnabled(true);


    std::cerr << "Import failed: " << error.toStdString() << '\n';
}

void ImagesTab::OnImageSelectionChanged()
{
    const int row = m_imageList->currentRow();

    if (row < 0 || row >= static_cast<int>(m_imageIdsInDisplayOrder.size()))
    {
        m_previewLabel->setText("Image Preview");
        m_previewLabel->setPixmap(QPixmap());
        return;
    }

    const auto imageId = m_imageIdsInDisplayOrder[row];
    const auto& project = m_application.Project();

    const auto it = project.images.find(imageId);
    if (it == project.images.end())
    {
        m_previewLabel->setText("Image not found");
        m_previewLabel->setPixmap(QPixmap());
        return;
    }

    const QString imagePath = QString::fromStdString(it->second.path);

    QPixmap pixmap(imagePath);

    if (pixmap.isNull())
    {
        m_previewLabel->setText("Failed to load image");
        m_previewLabel->setPixmap(QPixmap());
        return;
    }

    if (project.saliencyImages.find(imageId) != project.saliencyImages.end()) { // check if present
        if (!project.saliencyImages.at(imageId).saliency.empty()) {
            // expose gui to openCV image processing operations?
        }
    }

    m_previewLabel->setPixmap(
        pixmap.scaled(
            m_previewLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation));
}

void ImagesTab::RefreshImageMaskPreview()
{
    // for currently displayed image
    // call this after slider changed and right after masking finished
    // if no image is chosen display tha first image




}

void ImagesTab::OnRemoveClicked()
{
    std::cout << "Remove button clicked. Functionality not implemented yet." << std::endl;
}

void ImagesTab::OnMaskClicked()
{
    //std::cout << "Mask button clicked. Functionality not implemented yet." << std::endl;

    if (m_application.Project().images.empty()) {
        std::cout << "No images to mask. Import images first\n";
        return;
    }

    m_progressBar->setVisible(true);
    m_importButton->setEnabled(false);
    m_maskButton->setEnabled(false);
    m_removeButton->setEnabled(false);

    int maskingMethod = 0; // u2net. Nothing else for now but could add my DoG method and circular/ellyptic
    m_application.GenerateImageMasksAsync(maskingMethod);
}

void ImagesTab::OnMaskFinished(const QString& operationName)
{
    if (operationName != "GenerateImageMasks")
    {
        return; // not our operation
    }

    m_progressBar->setVisible(false);
    m_importButton->setEnabled(true);
    m_maskButton->setEnabled(true);
    m_removeButton->setEnabled(true);

    // show first image preview with mask
    // ...
}

void ImagesTab::OnMaskFailed(const QString& operationName, const QString& error)
{
    if (operationName != "GenerateImageMasks")
    {
        return; // not our operation
    }

    m_progressBar->setVisible(false);
    m_importButton->setEnabled(true);
    m_maskButton->setEnabled(true);
    m_removeButton->setEnabled(true);


    std::cerr << "GenerateImageMasks failed: " << error.toStdString() << '\n';
}

void ImagesTab::RefreshImageList()
{
    m_imageList->clear();
    m_imageIdsInDisplayOrder.clear();

    const auto& project = m_application.Project();

    for (const auto& [id, image] : project.images)
    {
        m_imageIdsInDisplayOrder.push_back(id);

        const auto filename = std::filesystem::path(image.path).filename().string();

        m_imageList->addItem(QString::fromStdString(filename));
    }
}

std::vector<std::filesystem::path> ImagesTab::CollectImages(const QList<QUrl>& urls)
{
    std::unordered_set<std::string> validExtensions{ ".jpg", ".jpeg", ".png", ".bmp", ".tiff" };

    std::vector<std::filesystem::path> imagePaths;

    for (const auto& url : urls)
    {
        std::filesystem::path path = url.toLocalFile().toStdString();

        if (std::filesystem::is_directory(path))
        {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(path))
            {
                if (entry.is_regular_file())
                {
                    std::string ext = entry.path().extension().string();

                    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return std::tolower(c); });

                    if (validExtensions.count(ext))
                    {
                        imagePaths.push_back(entry.path());
                    }
                }
            }
        }
        else if (std::filesystem::is_regular_file(path))
        {
            std::string ext = path.extension().string();

            std::transform(ext.begin(), ext.end(), ext.begin(),
                [](unsigned char c) { return std::tolower(c); });

            if (validExtensions.count(ext))
            {
                imagePaths.push_back(path);
            }
        }
    }

    return imagePaths;
}



void ImagesTab::dragEnterEvent(QDragEnterEvent* event)
{
    if (event->mimeData()->hasUrls())
    {
        event->acceptProposedAction();
    }
}

void ImagesTab::dropEvent(QDropEvent* event)
{
    const QList<QUrl> urls = event->mimeData()->urls();

    std::vector<std::filesystem::path> paths = CollectImages(urls);

    if (!paths.empty())
    {
        // show progress bar
        m_progressBar->setVisible(true);
        m_importButton->setEnabled(false);

        m_application.ImportImagesAsync(paths);
    }
}