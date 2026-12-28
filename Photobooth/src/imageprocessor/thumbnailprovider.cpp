#include "thumbnailprovider.h"
#include <QImageReader>
#include <QUrl>
#include <QFileInfo>
#include <QDebug>
#include <QMutexLocker>

ThumbnailProvider* ThumbnailProvider::s_instance = nullptr;

ThumbnailProvider* ThumbnailProvider::instance() {
    return s_instance;
}

ThumbnailProvider::ThumbnailProvider()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
    // Cấp phát tối đa 50MB cho bộ nhớ Cache chứa ảnh Thumbnail
    m_cache.setMaxCost(50 * 1024 * 1024);
    s_instance = this;
}

ThumbnailProvider::~ThumbnailProvider()
{
    if (s_instance == this)
        s_instance = nullptr;
}

QImage ThumbnailProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    QString localPath = id;

    // Tiền xử lý đường dẫn từ QML gửi xuống
    if (localPath.startsWith("file:///")) {
        localPath = QUrl(localPath).toLocalFile();
    }

    // Cache key: images added through insertImage() are found by their exact id;
    // images read from disk are keyed by path AND requested size, so two
    // requests for the same file at different sizes never share a result.
    const QString sizedKey = requestedSize.isValid()
        ? QStringLiteral("%1@%2x%3").arg(localPath).arg(requestedSize.width()).arg(requestedSize.height())
        : localPath + QStringLiteral("@default");

    {
        QMutexLocker locker(&m_mutex);
        QImage *cachedImage = m_cache.object(localPath);
        if (!cachedImage)
            cachedImage = m_cache.object(sizedKey);
        if (cachedImage) {
            const QImage result = *cachedImage;
            locker.unlock();
            if (size) *size = result.size();
            return result;
        }
    }

    // Nếu chưa có trong Cache, tiến hành đọc file bằng QImageReader
    QImageReader reader(localPath);
    reader.setAutoTransform(true); // Tự động xoay ảnh theo metadata EXIF nếu có

    QSize originalSize = reader.size();
    // Kích thước mặc định nếu QML không truyền requestedSize
    QSize targetSize = requestedSize.isValid() ? requestedSize : QSize(400, 400);

    // Yêu cầu IO chỉ giải mã ảnh ở kích thước nhỏ (Scale down lúc read)
    if (originalSize.isValid()) {
        reader.setScaledSize(originalSize.scaled(targetSize, Qt::KeepAspectRatioByExpanding));
    }

    QImage image = reader.read();
    if (image.isNull()) {
        qWarning() << "ThumbnailProvider: Failed to load image" << localPath;
        // Trả về ảnh xám dự phòng nếu lỗi
        image = QImage(targetSize, QImage::Format_RGB32);
        image.fill(Qt::gray);
    }

    if (size) *size = image.size();

    // Đưa ảnh đã scale vào Cache
    {
        QMutexLocker locker(&m_mutex);
        m_cache.insert(sizedKey, new QImage(image), image.sizeInBytes());
    }

    return image;
}

void ThumbnailProvider::insertImage(const QString &id, const QImage &img) {
    QMutexLocker locker(&m_mutex);
    m_cache.insert(id, new QImage(img), img.sizeInBytes());
}
