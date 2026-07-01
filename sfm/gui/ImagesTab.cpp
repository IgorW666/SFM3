#include "stdafx.h"

#include <sfm/gui/ImagesTab.h>

#include <QListWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
//#include <QPixmap>

#include <filesystem>

ImagesTab::ImagesTab(sfm::app::SfMApplication& app, QWidget* parent) :
    QWidget(parent),
	m_application(app)
{
    // Main vertical layout
    m_mainLayout = new QVBoxLayout(this);

    // Upper area
    m_contentLayout = new QHBoxLayout();

    // Image list
    m_imageList = new QListWidget();
    m_imageList->setMinimumWidth(200);

    // Preview area
    m_previewLabel = new QLabel("Image Preview");
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setMinimumSize(400, 300);
    m_previewLabel->setFrameStyle(QFrame::Box);

    m_contentLayout->addWidget(m_imageList);
    m_contentLayout->addWidget(m_previewLabel, 1); // stretch factor

    // Button row
    m_buttonLayout = new QHBoxLayout();
    m_importButton = new QPushButton("Import");
    m_removeButton = new QPushButton("Remove");
    m_maskButton = new QPushButton("Mask");
    m_exportButton = new QPushButton("Export");

    m_buttonLayout->addWidget(m_importButton);
    m_buttonLayout->addWidget(m_removeButton);
    m_buttonLayout->addWidget(m_maskButton);
    m_buttonLayout->addWidget(m_exportButton);
    m_buttonLayout->addStretch();

    // Assemble everything
    m_mainLayout->addLayout(m_contentLayout);
    m_mainLayout->addLayout(m_buttonLayout);

	// Connect signals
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

    m_application.ImportImages(
        dir.toStdString());

	auto& project = m_application.Project();    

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

    const QString imagePath =
        QString::fromStdString(it->second.path);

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
    if (event->mimeData()->hasUrls())
    {
        event->acceptProposedAction();
    }
}

/*void ImagesTab::dropEvent(QDropEvent* event)
{
    const QList<QUrl> urls = event->mimeData()->urls();

    if (urls.isEmpty())
        return;

    const QString path = urls.first().toLocalFile();

    QFileInfo info(path);

    if (!info.isDir())
        return;

    m_application.ImportImages(path.toStdString());

    RefreshImageList();

    event->acceptProposedAction();
}*/

void ImagesTab::dropEvent(QDropEvent* event)
{
    const QList<QUrl> urls = event->mimeData()->urls();

    for (const QUrl& url : urls)
    {
        const QString path = url.toLocalFile();
        QFileInfo info(path);

        if (info.isDir())
        {
            // Import everything in the directory
            m_application.ImportImages(path.toStdString());
        }
        else if (info.isFile())
        {
            // Import a single image
            //m_application.ImportImage(path.toStdString());
        }
    }

    RefreshImageList();

    event->acceptProposedAction();
}