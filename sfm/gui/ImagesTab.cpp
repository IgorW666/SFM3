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

#include <QPainter> // for image + mask composition

#include <filesystem>
#include <algorithm>
#include <cctype>
#include <unordered_set>
#include <iostream>

namespace {
    
    /*QImage MatToQImage(const cv::Mat& mat) {
        if (mat.empty()) {
            return QImage();
        }

        // for greyscale
        if (mat.channels() == 1) {
            if (mat.type() == CV_8U) {
                // Create QImage from grayscale CV_8U data
                QImage img(mat.data, mat.cols, mat.rows, mat.step, QImage::Format_Grayscale8);
                return img.copy(); // copy to ensure data ownership
            }
        }

        // for other formats, convert to RGB if needed
        cv::Mat displayMat;
        if (mat.type() == CV_8U) {
            displayMat = mat;
        }
        else {
            mat.convertTo(displayMat, CV_8U);
        }

        return QImage(displayMat.data, displayMat.cols, displayMat.rows,
            displayMat.step, QImage::Format_Grayscale8).copy();
    }*/

    QImage MatToQImage(const cv::Mat& mat)
    {
        if (mat.empty() || mat.type() != CV_8UC1)
        {
            return {};
        }

        const QImage image(
            mat.data,
            mat.cols,
            mat.rows,
            static_cast<int>(mat.step),
            QImage::Format_Grayscale8);

        return image.copy();
    }
}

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

/*void ImagesTab::OnImageSelectionChanged()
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
            RefreshImageMaskPreview();
        }
    }

    m_previewLabel->setPixmap(
        pixmap.scaled(
            m_previewLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation));
}*/

/*void ImagesTab::RefreshImageMaskPreview()
{
    // for currently displayed image
    // call this after slider changed and right after masking finished
    // if no image is chosen display tha first image

    const int row = m_imageList->currentRow();

    if (row < 0 || row >= static_cast<int>(m_imageIdsInDisplayOrder.size())) {
        m_previewLabel->setText("Image Preview");
        m_previewLabel->setPixmap(QPixmap());
        return;
    }

    const auto imageId = m_imageIdsInDisplayOrder[row];
    const auto& project = m_application.Project();

    // Get original image
    const auto imgIt = project.images.find(imageId);
    if (imgIt == project.images.end()) {
        m_previewLabel->setText("Image not found");
        return;
    }

    const QString imagePath = QString::fromStdString(imgIt->second.path);
    QPixmap originalPixmap(imagePath);

    if (originalPixmap.isNull()) {
        m_previewLabel->setText("Failed to load image");
        return;
    }

    // Get saliency mask if available
    const auto saliencyIt = project.saliencyImages.find(imageId);
    if (saliencyIt == project.saliencyImages.end() || saliencyIt->second.saliency.empty()) {
        // No mask, show original image
        m_previewLabel->setPixmap(
            originalPixmap.scaled(
                m_previewLabel->size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation));
        return;
    }

    // Convert mask to QImage and overlay on original
    const auto& saliency = saliencyIt->second;
    QImage maskImage = MatToQImage(saliency.saliency);

    if (maskImage.isNull()) {
        m_previewLabel->setPixmap(
            originalPixmap.scaled(
                m_previewLabel->size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation));
        return;
    }

    // Create overlay: convert mask to semi-transparent red overlay
    QImage overlay(maskImage.width(), maskImage.height(), QImage::Format_ARGB32);
    overlay.fill(Qt::transparent);

    for (int y = 0; y < maskImage.height(); ++y) {
        for (int x = 0; x < maskImage.width(); ++x) {
            uchar maskValue = maskImage.pixelColor(x, y).red(); // grayscale

            // Apply threshold and colorize
            if (maskValue > saliency.threshold) {
                overlay.setPixelColor(x, y, QColor(0, 255, 0, 150)); // Green with transparency
            }
        }
    }

    // composite original + overlay
    QImage composite = originalPixmap.toImage().convertToFormat(QImage::Format_ARGB32);
    QPainter painter(&composite);
    painter.drawImage(0, 0, overlay);
    painter.end();

    // Scale and display
    m_previewLabel->setPixmap(
        QPixmap::fromImage(composite).scaled(
            m_previewLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation));

}*/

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

    // Check if mask exists and display accordingly
    const auto saliencyIt = project.saliencyImages.find(imageId);
    if (saliencyIt != project.saliencyImages.end() && !saliencyIt->second.saliency.empty()) {
        RefreshImageMaskPreview();
        return;
    }

    // No mask, show original image
    const QString imagePath = QString::fromStdString(it->second.path);
    QPixmap pixmap(imagePath);

    if (pixmap.isNull())
    {
        m_previewLabel->setText("Failed to load image");
        m_previewLabel->setPixmap(QPixmap());
        return;
    }

    m_previewLabel->setPixmap(
        pixmap.scaled(
            m_previewLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation));
}

/*void ImagesTab::RefreshImageMaskPreview()
{
    // for currently displayed image
    // call this after slider changed and right after masking finished
    // if no image is chosen display tha first image

    const int row = m_imageList->currentRow();

    if (row < 0 || row >= static_cast<int>(m_imageIdsInDisplayOrder.size())) {
        m_previewLabel->setText("Image Preview");
        m_previewLabel->setPixmap(QPixmap());
        return;
    }

    const auto imageId = m_imageIdsInDisplayOrder[row];
    const auto& project = m_application.Project();

    // Get original image
    const auto imgIt = project.images.find(imageId);
    if (imgIt == project.images.end()) {
        m_previewLabel->setText("Image not found");
        return;
    }

    const QString imagePath = QString::fromStdString(imgIt->second.path);
    QPixmap originalPixmap(imagePath);

    if (originalPixmap.isNull()) {
        m_previewLabel->setText("Failed to load image");
        return;
    }

    // Get saliency mask if available
    const auto saliencyIt = project.saliencyImages.find(imageId);
    if (saliencyIt == project.saliencyImages.end() || saliencyIt->second.saliency.empty()) {
        // No mask, show original image
        m_previewLabel->setPixmap(
            originalPixmap.scaled(
                m_previewLabel->size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation));
        return;
    }

    // Convert mask to QImage
    const auto& saliency = saliencyIt->second;
    QImage maskImage = MatToQImage(saliency.saliency);

    if (maskImage.isNull()) {
        m_previewLabel->setPixmap(
            originalPixmap.scaled(
                m_previewLabel->size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation));
        return;
    }

    // Scale both to match original image size
    QImage scaledMask = maskImage.scaled(originalPixmap.width(), originalPixmap.height(),
        Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    // Create overlay at display size using faster method
    QImage composite = originalPixmap.toImage().convertToFormat(QImage::Format_ARGB32);

    // Apply mask overlay using direct pixel access (faster than pixelColor loop)
    for (int y = 0; y < scaledMask.height(); ++y) {
        QRgb* compositeLine = reinterpret_cast<QRgb*>(composite.scanLine(y));
        const QRgb* maskLine = reinterpret_cast<const QRgb*>(scaledMask.scanLine(y));

        for (int x = 0; x < scaledMask.width(); ++x) {
            uchar maskValue = qGray(maskLine[x]); // Extract grayscale value

            // Apply threshold and blend green overlay
            if (maskValue > saliency.threshold) {
                // Blend with green: 50% original, 50% green
                QRgb orig = compositeLine[x];
                compositeLine[x] = qRgba(
                    qRed(orig) / 2,
                    qGreen(orig) / 2 + 128,
                    qBlue(orig) / 2,
                    255
                );
            }
        }
    }

    // Scale and display
    m_previewLabel->setPixmap(
        QPixmap::fromImage(composite).scaled(
            m_previewLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation));
}*/

void ImagesTab::RefreshImageMaskPreview()
{
    // for currently displayed image
    // call this after slider changed and right after masking finished
    // if no image is chosen display tha first image

    const int row = m_imageList->currentRow();

    if (row < 0 || row >= static_cast<int>(m_imageIdsInDisplayOrder.size())) {
        m_previewLabel->setText("Image Preview");
        m_previewLabel->setPixmap(QPixmap());
        return;
    }

    const auto imageId = m_imageIdsInDisplayOrder[row];
    const auto& project = m_application.Project();

    // Get original image
    const auto imgIt = project.images.find(imageId);
    if (imgIt == project.images.end()) {
        m_previewLabel->setText("Image not found");
        return;
    }

    const QString imagePath = QString::fromStdString(imgIt->second.path);
    QPixmap originalPixmap(imagePath);

    if (originalPixmap.isNull()) {
        m_previewLabel->setText("Failed to load image");
        return;
    }

    // Get saliency mask if available
    const auto saliencyIt = project.saliencyImages.find(imageId);
    if (saliencyIt == project.saliencyImages.end() || saliencyIt->second.saliency.empty()) {
        // No mask, show original image
        m_previewLabel->setPixmap(
            originalPixmap.scaled(
                m_previewLabel->size(),
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation));
        return;
    }

    const auto& saliency = saliencyIt->second;
    QImage maskImage = MatToQImage(saliency.saliency);

    if (maskImage.isNull())
    {
        m_previewLabel->setText("Invalid mask format");
        m_previewLabel->setPixmap(QPixmap());
        return;
    }

    const QSize imageSize = originalPixmap.size();

    if (saliency.parentImgWidth > 0 && saliency.parentImgHeight > 0 &&
        (saliency.parentImgWidth != imageSize.width() ||
            saliency.parentImgHeight != imageSize.height()))
    {
        qDebug() << "Stored parent dimensions do not match loaded image dimensions:"
            << saliency.parentImgWidth << saliency.parentImgHeight
            << imageSize.width() << imageSize.height();
    }

    const QImage scaledMask = maskImage.scaled(imageSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    if (scaledMask.size() != originalPixmap.size())
    {
        m_previewLabel->setText("Mask and image dimensions do not match");
        m_previewLabel->setPixmap(QPixmap());
        return;
    }

    QImage composite = originalPixmap.toImage().convertToFormat(QImage::Format_ARGB32);

    for (int y = 0; y < composite.height(); ++y)
    {
        QRgb* imageLine = reinterpret_cast<QRgb*>(composite.scanLine(y));
        const uchar* maskLine = scaledMask.constScanLine(y);

        for (int x = 0; x < composite.width(); ++x)
        {
            /*if (maskLine[x] > saliency.threshold)
            {
                const QRgb original = imageLine[x];

                imageLine[x] = qRgba(
                    (qRed(original) + 0) / 2,
                    (qGreen(original) + 255) / 2,
                    qBlue(original) / 2,
                    255);
            }*/

            if (maskLine[x] <= saliency.threshold)
            {
                const QRgb original = imageLine[x];

                constexpr int darkeningPercent = 10;

                imageLine[x] = qRgba(
                    qRed(original) * darkeningPercent / 100,
                    qGreen(original) * darkeningPercent / 100,
                    qBlue(original) * darkeningPercent / 100,
                    255);
            }
        }
    }

    m_previewLabel->setPixmap(
        QPixmap::fromImage(composite).scaled(
            m_previewLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation));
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
    RefreshImageMaskPreview();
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