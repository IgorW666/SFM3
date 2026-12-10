//#include <stdafx.h>

#include <QImage>
#include <QImageReader>
#include <QString>

#include <opencv2/imgproc.hpp>

#include <sfm/algorithm/ImageLoaderQT.h>

#include <iostream>

namespace
{

    cv::Mat QImageToMat(const QImage& image)
    {
        switch (image.format())
        {
        case QImage::Format_Grayscale8:
        {
            cv::Mat mat(
                image.height(),
                image.width(),
                CV_8UC1,
                const_cast<uchar*>(image.bits()),
                image.bytesPerLine());

            return mat.clone();
        }

        case QImage::Format_RGB888:
        {
            cv::Mat mat(
                image.height(),
                image.width(),
                CV_8UC3,
                const_cast<uchar*>(image.bits()),
                image.bytesPerLine());

            cv::Mat bgr;
            cv::cvtColor(mat, bgr, cv::COLOR_RGB2BGR);
            return bgr;
        }

        default:
        {
            QImage converted = image.convertToFormat(QImage::Format_RGB888);

            cv::Mat mat(
                converted.height(),
                converted.width(),
                CV_8UC3,
                converted.bits(),
                converted.bytesPerLine());

            cv::Mat bgr;
            cv::cvtColor(mat, bgr, cv::COLOR_RGB2BGR);
            return bgr;
        }
        }
    }
}

cv::Mat sfm::algorithm::ImageLoaderQT::Load(
    const std::string& imagePath,
    const ImageLoadingParams& params)
{
    QImageReader::setAllocationLimit(0); // disable limit

    QImageReader reader(QString::fromStdString(imagePath));

    if (params.scaleFactor > 0.0f && params.scaleFactor != 1.0f)
    {
        const QSize originalSize = reader.size();

        if (originalSize.isValid())
        {
            reader.setScaledSize(QSize(
                static_cast<int>(originalSize.width() * params.scaleFactor),
                static_cast<int>(originalSize.height() * params.scaleFactor)));
        }
    }

    QImage image = reader.read();

    if (image.isNull()) return cv::Mat();

    if (params.convertToGray) image = image.convertToFormat(QImage::Format_Grayscale8);

    return QImageToMat(image);
}

std::vector<cv::Mat> sfm::algorithm::ImageLoaderQT::Load(const std::vector<std::string> imagePaths, const ImageLoadingParams& params)
{
    std::cout << "ImageLoaderQT::Load multi version not implemented yet\n";
    return std::vector<cv::Mat>();
}
