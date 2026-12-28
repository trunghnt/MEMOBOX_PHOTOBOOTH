#ifndef INVOICEAPICLIENT_H
#define INVOICEAPICLIENT_H

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QUrl>
#include "iHttppostengine.h"

namespace HttpPost {
class HttpPostEngine;
}

class InvoiceApiClient : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString invoiceCode READ invoiceCode NOTIFY invoiceCodeChanged)

public:
    enum class PaymentMethod : int {
        QuickPayment = 0
    };
    struct InvoiceData {
        double  price         = 0.0;   // tổng tiền trước giảm giá
        QString voucherCode;
        int     paymentMethod = static_cast<int>(PaymentMethod::QuickPayment);
        int     quantity      = 1;
    };
    explicit InvoiceApiClient(HttpPost::HttpPostEngine *engine, QObject *parent = nullptr);
    void setBaseUrl(const QString &baseUrl);
    void setBoothId(const QString &boothId);
    QString invoiceCode() const { return m_invoiceCode; }
    Q_INVOKABLE void submitInvoice(double price, const QString &voucherCode, int paymentMethod, int quantity);

signals:
    void invoiceSucceeded();
    void invoiceFailed(const QString &reason);
    void invoiceCodeChanged(const QString &invoiceCode);

private:
    bool isValid(const InvoiceData &data, QString *reason) const;
    QJsonObject toJson(const InvoiceData &data) const;
    QUrl buildUrl() const;
    bool parseInvoiceCode(const QByteArray &body, QString *invoiceCode, QString *reason) const;
    void setInvoiceCode(const QString &invoiceCode);
    void reportFailure(const QString &reason);
    void handleResult(const HttpPost::PostResult &result);

    HttpPost::HttpPostEngine *m_engine;
    QString m_baseUrl;
    QString m_boothId;
    QString m_invoiceCode;
};

#endif // INVOICEAPICLIENT_H
