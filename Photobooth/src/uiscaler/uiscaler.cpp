#include "uiscaler.h"
#include <algorithm>

UiScaler::UiScaler(QObject *parent) : QObject(parent) {
    calculateRatio();
}

double UiScaler::windowWidth() const {
    return m_windowWidth;
}

void UiScaler::setWindowWidth(double newWidth) {
    if(qFuzzyCompare(m_windowWidth, newWidth)) return; // Hàm so sánh gần bằng
    m_windowWidth = newWidth;
    emit windowSizeChanged();
    calculateRatio();
}

double UiScaler::windowHeight() const {
    return m_windowHeight;
}

void UiScaler::setWindowHeight(double newHeight) {
    if(qFuzzyCompare(m_windowHeight, newHeight)) return;
    m_windowHeight = newHeight;
    emit windowSizeChanged();
    calculateRatio();
}

double UiScaler::ratio() const {
    return m_ratio;
}

void UiScaler::calculateRatio() {
    double width_ratio = m_windowWidth/m_baseWidth;
    double height_ratio = m_windowHeight/m_baseHeight;

    double newRatio = std::min(width_ratio, height_ratio);

    if(!qFuzzyCompare(newRatio, m_ratio)) {
        m_ratio = newRatio;
        emit ratioChanged();
    }
}

double UiScaler::dp(double value) const {
    return value * m_ratio;
}

double UiScaler::sp(double value) const {
    return value * m_ratio;
}
