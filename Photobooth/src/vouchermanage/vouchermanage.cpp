#include "vouchermanage.h"
#include "getapiclient.h"
#include <QPointer>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDebug>

VoucherManage::VoucherManage(GetApiClient *api, QObject *parent)
    : QObject(parent), m_api(api), m_isLoading(false)
{
}

void VoucherManage::setIsLoading(bool loading) {
    if (m_isLoading != loading) {
        m_isLoading = loading;
        emit isLoadingChanged();
    }
}

void VoucherManage::fetchVouchers(const QString &code)
{
    if (m_isLoading) return;
    if (m_lastCode != code) {
        m_lastCode = code;
        emit lastCodeChanged();
    }
    setIsLoading(true);

    // Route cho booth (HMAC). "/api/Vouchers/{id}" là tra theo id, chỉ dành cho admin (JWT).
    const QString path = QStringLiteral("/api/Vouchers/code/") + code;
    qDebug() << "Photobooth gọi API tìm Voucher với path:" << path;

    QPointer<VoucherManage> self(this);
    m_api->getRaw(path, QUrlQuery(), [self](ApiResult<QByteArray> r) {
        if (!self)
            return;
        self->setIsLoading(false);
        if (!r.ok()) {
            if (r.httpStatus == 404) {
                qDebug() << "Voucher không tồn tại (HTTP 404):" << self->m_lastCode;
                emit self->voucherNotFound();
            } else {
                qWarning() << "Lỗi kết nối mạng API Voucher:" << r.error;
                emit self->errorOccurred(r.error);
            }
            return;
        }
        self->onReplyFinished(r.value);
    });
}

void VoucherManage::onReplyFinished(const QByteArray &responseData)
{
    QJsonDocument jsonDoc = QJsonDocument::fromJson(responseData);

    if (!jsonDoc.isNull()) {
        QVariantList newList;
        QJsonArray jsonArray;

        if (jsonDoc.isArray()) {
            jsonArray = jsonDoc.array();
        } else if (jsonDoc.isObject()) {
            QJsonObject jsonObj = jsonDoc.object();
            if (jsonObj.contains("data") && jsonObj["data"].isArray()) {
                jsonArray = jsonObj["data"].toArray();
            } else if (jsonObj.contains("items") && jsonObj["items"].isArray()) {
                jsonArray = jsonObj["items"].toArray();
            } else {
                newList.append(jsonObj.toVariantMap());
            }
        }

        for (const QJsonValue &value : jsonArray) {
            if (value.isObject()) {
                newList.append(value.toObject().toVariantMap());
            }
        }

        m_vouchers = newList;
        emit vouchersChanged();

        if (m_vouchers.isEmpty()) {
            qDebug() << "API chạy thành công nhưng không tìm thấy voucher nào khớp.";
            emit voucherNotFound(); // Phát tín hiệu báo cho QML biết voucher nhập bị sai/không tồn tại
        } else {
            qDebug() << "Tìm thấy thành công" << m_vouchers.size() << "vouchers phù hợp.";
        }
    } else {
        // Trường hợp phản hồi trả về rỗng hoàn toàn hoặc sai định dạng JSON
        emit voucherNotFound();
    }
}
