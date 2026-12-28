#include "photoslotmodel.h"
#include <QSet>
#include <QDebug>

namespace {

PhotoSlot makeSlot(int x, int y, int w, int h, int group)
{
    PhotoSlot slot;
    slot.x = x;
    slot.y = y;
    slot.w = w;
    slot.h = h;
    slot.group = group;
    return slot;
}

}

photoslotmodel::photoslotmodel(QObject *parent)
    : QAbstractListModel(parent)
{
}

// Bảng layout của từng loại frame (tọa độ trên ảnh frame 1200 x 1800)
QVector<PhotoSlot> photoslotmodel::createSlots(int framecut)
{
    QVector<PhotoSlot> slotList;

    if (framecut == FourCut)
    {
        // 8 slot: cột trái (0-3) rồi cột phải (4-7). Slot i và i+4 cùng hàng -> cùng group
        const int rowY[4] = {59, 433, 807, 1181};

        for (int i = 0; i < 8; i++)
        {
            int x = (i < 4) ? 60 : 644;
            int y = rowY[i % 4];
            slotList.append(makeSlot(x, y, 496, 354, i % 4));
        }
    }
    else if (framecut == EightCut)
    {
        // 8 slot: điền lần lượt trái -> phải, từng hàng. Mỗi slot một group
        for (int i = 0; i < 8; i++)
        {
            int x = (i % 2 == 0) ? 60 : 610;
            int y = 60 + (i / 2) * 374;
            slotList.append(makeSlot(x, y, 530, 354, i));
        }
    }
    else if (framecut == MultiCut)
    {
        // 4 slot theo đúng thứ tự: (60,59) (60,808) (610,59) (610,808)
        const int posX[4] = {60, 60, 610, 610};
        const int posY[4] = {59, 808, 59, 808};

        for (int i = 0; i < 4; i++)
        {
            slotList.append(makeSlot(posX[i], posY[i], 530, 729, i));
        }
    }
    else
    {
        qWarning() << "photoslotmodel: framecut không được hỗ trợ:" << framecut;
    }

    return slotList;
}

int photoslotmodel::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent)

    return m_slots.size();
}

QVariant photoslotmodel::data(const QModelIndex &index, int role) const
{
    if(!index.isValid() || index.row() < 0 || index.row() >= m_slots.size())
        return QVariant();

    const PhotoSlot &slot = m_slots[index.row()];

    switch(role)
    {
    case imageRole:
        return slot.imagePath;

    case visibleRole:
        return slot.photoVisible;

    case xRole:
        return slot.x;

    case yRole:
        return slot.y;

    case widthRole:
        return slot.w;

    case heightRole:
        return slot.h;
    }

    return QVariant();
}

QHash<int, QByteArray> photoslotmodel::roleNames() const
{
    return {
        {imageRole, "imagePath"},
        {visibleRole, "visibleRole"},
        {xRole, "slotX"},
        {yRole, "slotY"},
        {widthRole, "slotWidth"},
        {heightRole, "slotHeight"}
    };
}

int photoslotmodel::slotCount() const
{
    return m_slots.size();
}

int photoslotmodel::pickCount() const
{
    QSet<int> groups;
    for (const auto& slot : m_slots) {
        groups.insert(slot.group);
    }
    return groups.size();
}

int photoslotmodel::selectedCount() const
{
    QSet<int> groups;
    for (const auto& slot : m_slots) {
        if (slot.photoVisible) {
            groups.insert(slot.group);
        }
    }
    return groups.size();
}

bool photoslotmodel::isFull() const
{
    if (m_slots.isEmpty()) return false;
    for (const auto& slot : m_slots) {
        if (!slot.photoVisible) return false;
    }
    return true;
}

qreal photoslotmodel::photoAspectRatio(int framecut) const
{
    const QVector<PhotoSlot> slotList = createSlots(framecut);
    if (slotList.isEmpty()) return 0;

    // Các slot trong cùng một loại frame có kích thước giống nhau
    return static_cast<qreal>(slotList.first().w) / slotList.first().h;
}

bool photoslotmodel::isSelected(const QString &path) const
{
    for (const auto& slot : m_slots) {
        if (slot.photoVisible && slot.imagePath == path) {
            return true;
        }
    }
    return false;
}

void photoslotmodel::setupSlots(int framecut)
{
    beginResetModel();

    m_slots = createSlots(framecut);

    endResetModel();

    emit slotCountChanged();
    emit isFullChanged();
    emit selectionChanged();
}

void photoslotmodel::setGroup(int group, const QString &path, bool visible)
{
    for(int i = 0; i < m_slots.size(); i++)
    {
        if(m_slots[i].group != group)
            continue;

        m_slots[i].imagePath = path;
        m_slots[i].photoVisible = visible;

        emit dataChanged(index(i), index(i), {imageRole, visibleRole});
    }

    emit isFullChanged();
    emit selectionChanged();
}

void photoslotmodel::addPhoto(const QString &path)
{
    // Tìm slot trống đầu tiên, rồi điền cả group của slot đó
    for(int i = 0; i < m_slots.size(); i++)
    {
        if(!m_slots[i].photoVisible)
        {
            setGroup(m_slots[i].group, path, true);
            return;
        }
    }
}

void photoslotmodel::removePhoto(int indexValue)
{
    if(indexValue < 0 || indexValue >= m_slots.size())
        return;

    // 4cut: xóa cả cặp cùng hàng
    setGroup(m_slots[indexValue].group, "", false);
}

void photoslotmodel::clearAll()
{
    if(m_slots.isEmpty())
        return;

    for(int i = 0; i < m_slots.size(); i++)
    {
        m_slots[i].imagePath = "";
        m_slots[i].photoVisible = false;
    }

    // Phát tín hiệu 1 lần sau vòng lặp (code cũ phát trong vòng lặp)
    emit dataChanged(index(0), index(m_slots.size() - 1), {imageRole, visibleRole});
    emit isFullChanged();
    emit selectionChanged();
}
