#ifndef PHOTOSLOTMODEL_H
#define PHOTOSLOTMODEL_H

#include <QVector>
#include <QString>
#include <QAbstractListModel>

struct PhotoSlot {
    QString imagePath;
    bool photoVisible = false;

    // Vị trí và kích thước hole trên ảnh frame 1200x1800
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    // Các slot cùng group sẽ được điền / xóa cùng lúc (4cut: 2 ô cùng hàng)
    int group = 0;
};

class photoslotmodel : public QAbstractListModel {
    Q_OBJECT

    Q_PROPERTY(bool isFull READ isFull NOTIFY isFullChanged)
    Q_PROPERTY(int slotCount READ slotCount NOTIFY slotCountChanged)
    Q_PROPERTY(int pickCount READ pickCount NOTIFY slotCountChanged)
    Q_PROPERTY(int selectedCount READ selectedCount NOTIFY selectionChanged)
    Q_PROPERTY(int frameWidth READ frameWidth CONSTANT)
    Q_PROPERTY(int frameHeight READ frameHeight CONSTANT)

public:
    explicit photoslotmodel(QObject *parent = nullptr);

    enum FrameType {
        FourCut = 4,
        EightCut = 8,
        MultiCut = 9
    };

    enum Roles{
        imageRole = Qt::UserRole + 1,
        visibleRole,
        xRole,
        yRole,
        widthRole,
        heightRole
    };

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;

    QVariant data(const QModelIndex &index, int role) const override;

    QHash<int, QByteArray> roleNames() const override;

    int slotCount() const;
    int pickCount() const;
    int selectedCount() const;
    bool isFull() const;
    int frameWidth() const { return kFrameWidth; }
    int frameHeight() const { return kFrameHeight; }

    Q_INVOKABLE qreal photoAspectRatio(int framecut) const;
    Q_INVOKABLE bool isSelected(const QString &path) const;
    Q_INVOKABLE void setupSlots(int framecut);
    Q_INVOKABLE void addPhoto(const QString &path);
    Q_INVOKABLE void removePhoto(int index);
    Q_INVOKABLE void clearAll();

signals:
    void slotCountChanged();
    void isFullChanged();
    void selectionChanged();

private:
    static QVector<PhotoSlot> createSlots(int framecut);
    void setGroup(int group, const QString &path, bool visible);

    static constexpr int kFrameWidth = 1200;
    static constexpr int kFrameHeight = 1800;

    QVector<PhotoSlot> m_slots;
};

#endif // PHOTOSLOTMODEL_H
