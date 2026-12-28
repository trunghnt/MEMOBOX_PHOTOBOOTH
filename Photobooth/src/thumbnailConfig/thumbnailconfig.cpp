#include "thumbnailconfig.h"

ThumbnailConfig::ThumbnailConfig(QObject *parent) : QObject(parent), m_baseH(101), m_baseW(150) {}

double ThumbnailConfig::baseH() const {
    return m_baseH;
}

double ThumbnailConfig::baseW() const {
    return m_baseW;
}

void ThumbnailConfig::calculateThumbnailConfig(const int &imageNumber, double width, double height, const double &baseCompare) {
    double temp_cal = imageNumber/2 * height + (imageNumber/2 - 1) * 5;
    while(temp_cal > baseCompare) {
        width = width - 10;
        height = width * 354/530;
        temp_cal = imageNumber/2 * height + (imageNumber/2 - 1) * 5;
    }
    m_baseH = height;
    m_baseW = width;

    emit basesizeChanged();
}
