#include "invoiceapiclient.h"
#include "httppostengine.h"
#include "serverconfig.h"
#include <QJsonDocument>
#include <QJsonValue>
#include <QMetaObject>
#include <QPointer>
#include <QUrl>
#include <QtDebug>
#include <QtGlobal>
#include <QJsonParseError>

namespace {

const QString kDefaultBaseUrl = QString::fromLatin1(ServerConfig::kBaseUrl);
const QString kDefaultBoothId = QString::fromLatin1(ServerConfig::kBoothId);

QJsonValue paymentMethodToJson(int method)
{
    switch (static_cast<InvoiceApiClient::PaymentMethod>(method)) {
    case InvoiceApiClient::PaymentMethod::QuickPayment:
        return QJsonValue(method);
    }
    return QJsonValue(QJsonValue::Null);
}

}

InvoiceApiClient::InvoiceApiClient(HttpPost::HttpPostEngine *engine, QObject *parent)
    : QObject(parent), m_engine(engine), m_baseUrl(kDefaultBaseUrl), m_boothId(kDefaultBoothId)
{

}

void InvoiceApiClient::setBaseUrl(const QString &baseUrl)
{
    m_baseUrl = baseUrl;
}

void InvoiceApiClient::setBoothId(const QString &boothId)
{
    m_boothId = boothId;
}

void InvoiceApiClient::submitInvoice(double price, const QString &voucherCode, int paymentMethod, int quantity)
{
    const InvoiceData data{price,voucherCode.trimmed(), paymentMethod, quantity};
    QString reason;
    if (!isValid(data, &reason)) {
        reportFailure(reason);
        return;
    }

    setInvoiceCode(QString());

    const QJsonDocument document(toJson(data));
    const QUrl url = buildUrl();
    qInfo().noquote() << "[Invoice] POST" << url.toString()
                      << document.toJson(QJsonDocument::Compact);

    const QPointer<InvoiceApiClient> guard(this);

    HttpPost::PostOptions options;
    options.onFinished = [guard](const HttpPost::PostResult &result) {
        if (!guard)
            return;
        QMetaObject::invokeMethod(guard.data(), [guard, result]() {
            if (guard)
                guard->handleResult(result);
        }, Qt::QueuedConnection);
    };

    m_engine->postJson(url, document, options);
}

bool InvoiceApiClient::isValid(const InvoiceData &data, QString *reason) const
{
    if (m_engine == nullptr) {
        *reason = QStringLiteral("HttpPostEngine is null.");
        return false;
    }
    if (m_baseUrl.isEmpty() || m_boothId.isEmpty()) {
        *reason = QStringLiteral("baseUrl or boothId is empty.");
        return false;
    }
    // Backend từ chối price <= 0.
    if (!qIsFinite(data.price) || data.price <= 0.0) {
        *reason = QStringLiteral("Invalid price: %1.").arg(data.price);
        return false;
    }
    if (data.quantity < 1) {
        *reason = QStringLiteral("Invalid quantity: %1.").arg(data.quantity);
        return false;
    }
    return true;
}

QJsonObject InvoiceApiClient::toJson(const InvoiceData &data) const
{
    QJsonObject object;
    object.insert(QStringLiteral("price"), data.price);
    object.insert(QStringLiteral("voucherCode"), data.voucherCode.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(data.voucherCode));
    object.insert(QStringLiteral("paymentMethod"), paymentMethodToJson(data.paymentMethod));
    object.insert(QStringLiteral("quantity"), data.quantity);
    return object;
}

QUrl InvoiceApiClient::buildUrl() const
{
    QString base = m_baseUrl;
    while (base.endsWith(QLatin1Char('/')))
        base.chop(1);
    const QString boothId = QString::fromLatin1(QUrl::toPercentEncoding(m_boothId));
    return QUrl(QStringLiteral("%1/api/Invoices/%2").arg(base, boothId));
}

void InvoiceApiClient::reportFailure(const QString &reason)
{
    qWarning().noquote() << "[Invoice] Failed:" << reason;
    emit invoiceFailed(reason);
}

void InvoiceApiClient::handleResult(const HttpPost::PostResult &result)
{
    if (!result.isSuccess()) {
        const QString reason =
            QStringLiteral("%1 | HTTP %2 | %3 | body: %4")
                .arg(QLatin1String(HttpPost::toString(result.error)))
                .arg(result.httpStatusCode)
                .arg(result.errorString,
                     QString::fromUtf8(result.body.left(300)));
        reportFailure(reason);
        return;
    }

    QString invoiceCode;
    QString parseReason;
    if (!parseInvoiceCode(result.body, &invoiceCode, &parseReason)) {
        reportFailure(QStringLiteral("HTTP %1 but cannot read invoiceCode: %2 | body: %3")
                          .arg(result.httpStatusCode)
                          .arg(parseReason, QString::fromUtf8(result.body.left(300))));
        return;
    }

    setInvoiceCode(invoiceCode);
    qInfo() << "[Invoice] OK. requestId:" << result.requestId
            << "HTTP" << result.httpStatusCode
            << "invoiceCode:" << m_invoiceCode;
    emit invoiceSucceeded();
}

bool InvoiceApiClient::parseInvoiceCode(const QByteArray &body, QString *invoiceCode, QString *reason) const
{
    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        *reason = QStringLiteral("Response is not valid JSON: %1").arg(parseError.errorString());
        return false;
    }
    if (!document.isObject()) {
        *reason = QStringLiteral("Response JSON is not an object.");
        return false;
    }

    const QString code = document.object().value(QStringLiteral("invoiceCode")).toString().trimmed();
    if (code.isEmpty()) {
        *reason = QStringLiteral("Response has no valid \"invoiceCode\".");
        return false;
    }

    *invoiceCode = code;
    return true;
}

void InvoiceApiClient::setInvoiceCode(const QString &invoiceCode)
{
    if (m_invoiceCode == invoiceCode)
        return;
    m_invoiceCode = invoiceCode;
    emit invoiceCodeChanged(m_invoiceCode);
}


