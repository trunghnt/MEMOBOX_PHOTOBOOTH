#ifndef IMAGEFILTER_H
#define IMAGEFILTER_H

#include <QObject>
#include <QImage>
#include <QColor>
#include <QPainter>
#include <QVector>
#include <QQmlEngine>

// Cấu trúc lưu trữ thông tin 1 lớp màu
struct ColorLayer {
    QColor color;
    qreal opacity;
    QPainter::CompositionMode mode;
};

class ImageFilter : public QObject
{
    Q_OBJECT
    QML_ELEMENT // Đăng ký class này thành Component trong QML (Tính năng Qt 6)

    // Property lưu ảnh gốc và ảnh đã xử lý để QML bind vào
    Q_PROPERTY(QString originalPath READ originalPath WRITE setOriginalPath NOTIFY originalPathChanged)
    Q_PROPERTY(QString processedImageUrl READ processedImageUrl NOTIFY processedImageUrlChanged)

public:
    explicit ImageFilter(QObject *parent = nullptr);
    static constexpr int kColorizeMode = 26;
    static QImage applyLayers(const QImage &src, const QVector<ColorLayer> &layers);

    QString originalPath() const;
    void setOriginalPath(const QString &path);

    QString processedImageUrl() const;

    // Các hàm Q_INVOKABLE để QML có thể gọi
    Q_INVOKABLE void clearLayers(); // Xóa cấu hình lớp màu chuẩn bị phủ
    Q_INVOKABLE void addLayer(const QString &hexColor, qreal opacity, int blendMode); // Thêm 1 lớp màu
    Q_INVOKABLE void applyFilter(); // Bắt đầu áp dụng các lớp màu lên ảnh
    Q_INVOKABLE void resetToOriginal(); // Đưa ảnh về lại như ban đầu

private:
    QString m_originalPath;
    QString m_processedImageUrl;
    QImage m_currentImage;
    QVector<ColorLayer> m_layers;

    //QString imageToBase64(const QImage &img);

signals:
    void originalPathChanged();
    void processedImageUrlChanged();
};

#endif // IMAGEFILTER_H
