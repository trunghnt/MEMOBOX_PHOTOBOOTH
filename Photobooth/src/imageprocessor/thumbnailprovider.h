#ifndef THUMBNAILPROVIDER_H
#define THUMBNAILPROVIDER_H

#include <QQuickImageProvider>
#include <QCache>
#include <QMutex>

class ThumbnailProvider : public QQuickImageProvider
{
public:
    ThumbnailProvider();
    ~ThumbnailProvider() override;
    static ThumbnailProvider* instance();
    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
    void insertImage(const QString &id, const QImage &img);

private:
    QCache<QString, QImage> m_cache;
    QMutex m_mutex;
    static ThumbnailProvider* s_instance;
};

#endif // THUMBNAILPROVIDER_H
