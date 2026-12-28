#ifndef UISCALER_H
#define UISCALER_H

#include <QObject>
#include <QtQml/qqml.h>

class UiScaler : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(double windowWidth READ windowWidth WRITE setWindowWidth NOTIFY windowSizeChanged)
    Q_PROPERTY(double windowHeight READ windowHeight WRITE setWindowHeight NOTIFY windowSizeChanged)
    Q_PROPERTY(double ratio READ ratio NOTIFY ratioChanged)

public:
    explicit UiScaler(QObject *parent = nullptr);

    double windowWidth() const;
    void setWindowWidth(double newWidth);

    double windowHeight() const;
    void setWindowHeight(double newHeight);

    double ratio() const;

    // Hai hàm chính dùng để tự động scale kích cỡ đối tượng (dp) và chữ (sp)
    Q_INVOKABLE double dp(double value) const;
    Q_INVOKABLE double sp(double value) const;
    Q_INVOKABLE void calculateRatio();
private:
    //void calculateRatio();

    const double m_baseWidth = 1920;
    const double m_baseHeight = 1080;
    double m_windowWidth = 1920;
    double m_windowHeight = 1080;
    double m_ratio = 1;

signals:
    void windowSizeChanged();
    void ratioChanged();
};

#endif // UISCALER_H
