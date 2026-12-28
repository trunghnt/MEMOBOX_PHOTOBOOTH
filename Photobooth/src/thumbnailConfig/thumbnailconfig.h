#ifndef THUMBNAILCONFIG_H
#define THUMBNAILCONFIG_H

#include <QObject>
#include <QtQml/qqml.h>

class ThumbnailConfig : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(double baseH READ baseH NOTIFY basesizeChanged)
    Q_PROPERTY(double baseW READ baseW NOTIFY basesizeChanged)
public:
    explicit ThumbnailConfig(QObject *parent = nullptr);
    double baseH() const;
    double baseW() const;
    Q_INVOKABLE void calculateThumbnailConfig(const int &imageNumber, double width, double height, const double &baseCompare);

signals:
    void basesizeChanged();

private:
    double m_baseH;
    double m_baseW;
};

#endif // THUMBNAILCONFIG_H
