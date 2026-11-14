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

    m_mainLayout->addLayout(m_contentLayout);
    m_mainLayout->addLayout(m_buttonLayout);

    connect(m_importButton, &QPushButton::clicked, this, &ImagesTab::OnImportClicked);
    connect(m_imageList, &QListWidget::currentRowChanged, this, &ImagesTab::OnImageSelectionChanged);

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

    // ImportImages expects std::vector<std::filesystem::path>
    std::vector<std::filesystem::path> paths;
    paths.push_back(std::filesystem::path(dir.toStdString()));
    m_application.ImportImages(paths);

    RefreshImageList();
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

    m_previewLabel->setPixmap(
        pixmap.scaled(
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
	std::cout << "Mask button clicked. Functionality not implemented yet." << std::endl;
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

void ImagesTab::dragEnterEvent(QDragEnterEvent* event)
{
    // Accept only if it contains file URLs
    if (!event || !event->mimeData())
    {
        event->ignore();
        return;
    }

    if (event->mimeData()->hasUrls())
    {
        // small optimization: check if any of the urls point to supported items
        const QList<QUrl> urls = event->mimeData()->urls();
        for (const QUrl& url : urls)
        {
            const QFileInfo info(url.toLocalFile());
            if (info.exists())
            {
                event->acceptProposedAction();
                return;
            }
        }
    }

    event->ignore();
}

/* Helper: supported extensions check */
static bool IsSupportedImage(const std::filesystem::path& p)
{
    static const std::unordered_set<std::string> supported = {
        ".jpg", ".jpeg", ".png", ".bmp", ".tif", ".tiff", ".gif"
    };

    std::string ext = p.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    return !ext.empty() && supported.find(ext) != supported.end();
}

static bool IsSupportedImage(const std::string& p)
{
    return IsSupportedImage(std::filesystem::path(p));
}

std::vector<std::filesystem::path> ImagesTab::CollectImages(const QList<QUrl>& urls)
{
    std::vector<std::filesystem::path> images;

    for (const auto& url : urls)
    {
        const QString local = url.toLocalFile();
        if (local.isEmpty())
            continue;

        QFileInfo info(local);

        if (info.isDir())
        {
            // iterate top-level entries in the directory
            try
            {
                for (const auto& entry : std::filesystem::directory_iterator(info.filePath().toStdString()))
                {
                    if (!entry.is_regular_file())
                        continue;

                    const auto& p = entry.path();
                    if (IsSupportedImage(p))
                        images.push_back(p);
                }
            }
            catch (const std::exception&)
            {
                // ignore directory iteration errors for now
            }
        }
        else if (info.isFile())
        {
            const auto p = std::filesystem::path(info.filePath().toStdString());
            if (IsSupportedImage(p)) images.push_back(p);
        }
    }

    return images;
}

// need to respect the filename order, added sorting below
/*void ImagesTab::dropEvent(QDropEvent* event)
{
    if (!event || !event->mimeData())
    {
        event->ignore();
        return;
    }

    const QList<QUrl> urls = event->mimeData()->urls();
    if (urls.isEmpty())
    {
        event->ignore();
        return;
    }

    auto images = CollectImages(urls);

    if (!images.empty())
    {
        m_application.ImportImages(images);
        RefreshImageList();
        event->acceptProposedAction();
    }
    else
    {
        event->ignore();
    }
}*/

void ImagesTab::dropEvent(QDropEvent* event)
{
    if (!event || !event->mimeData())
    {
        event->ignore();
        return;
    }

    QList<QUrl> urls = event->mimeData()->urls();

    if (urls.isEmpty())
    {
        event->ignore();
        return;
    }

    // sort by filename
    std::sort(urls.begin(), urls.end(),
        [](const QUrl& a, const QUrl& b)
        {
            return QString::compare(
                QFileInfo(a.toLocalFile()).fileName(),
                QFileInfo(b.toLocalFile()).fileName(),
                Qt::CaseInsensitive) < 0;
        });

    auto images = CollectImages(urls);

    if (!images.empty())
    {
        m_application.ImportImages(images);
        RefreshImageList();
        event->acceptProposedAction();
    }
    else
    {
        event->ignore();
    }
}