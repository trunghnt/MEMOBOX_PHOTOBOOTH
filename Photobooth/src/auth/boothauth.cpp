#include "boothauth.h"
#include "serverconfig.h"
#include <QDateTime>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>
#include <QUuid>
#include <cstdlib>
#include <cstring>

namespace {

// The backend rejects tokens older/newer than 60 s (BoothSecurity:ClockSkewSeconds).
// Report skew from half of that so the cause is visible before requests start failing.
constexpr qint64 kSkewWarnSeconds = 30;

QByteArray randomNonceHex()
{
    QByteArray nonce(BoothAuth::kNonceSize, Qt::Uninitialized);
    QRandomGenerator *rng = QRandomGenerator::system();   // thread-safe
    for (int i = 0; i < BoothAuth::kNonceSize; i += int(sizeof(quint32))) {
        const quint32 value = rng->generate();
        std::memcpy(nonce.data() + i, &value, sizeof(value));
    }
    return nonce.toHex();   // lower-case
}

}

BoothAuth::BoothAuth(const QString &boothId, const QByteArray &secret)
    : m_secret(secret)
{
    const QUuid uuid = QUuid::fromString(boothId.trimmed());
    if (uuid.isNull()) {
        m_invalidReason = QStringLiteral("Booth authentication: boothId is not a valid GUID.");
        return;
    }
    m_boothId = uuid.toString(QUuid::WithoutBraces).toLatin1();   // lower case, hyphens

    if (m_secret.size() != kSecretSize) {
        m_invalidReason = QStringLiteral("Booth authentication: the booth secret is missing or is not "
                                         "%1 bytes (set ServerConfig::kBoothSecretBase64).")
                              .arg(kSecretSize);
    }
}

const BoothAuth &BoothAuth::defaultInstance()
{
    static const BoothAuth instance(
        QString::fromLatin1(ServerConfig::kBoothId),
        QByteArray::fromBase64(QByteArray(ServerConfig::kBoothSecretBase64),
                               QByteArray::Base64Encoding | QByteArray::AbortOnBase64DecodingErrors));
    return instance;
}

QByteArray BoothAuth::createToken(qint64 unixSeconds, const QByteArray &nonceHex) const
{
    const QByteArray seconds = QByteArray::number(unixSeconds);
    const QByteArray message = m_boothId + '|' + seconds + '|' + nonceHex;
    const QByteArray signature =
        QMessageAuthenticationCode::hash(message, m_secret, QCryptographicHash::Sha256);

    return m_boothId + '.' + seconds + '.' + nonceHex + '.'
           + signature.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
}

QByteArray BoothAuth::authorizationValue() const
{
    if (!isValid())
        return QByteArray();
    return QByteArrayLiteral("Bearer ")
           + createToken(QDateTime::currentSecsSinceEpoch(), randomNonceHex());
}

QString BoothAuth::describeFailure(int httpStatus, const QByteArray &dateHeader)
{
    if (httpStatus != 401)
        return QString();

    QString hint = QStringLiteral("401: check the booth secret/boothId and the system clock");

    // "Date" is an HTTP-date, e.g. "Fri, 11 Dec 2026 10:00:00 GMT".
    const QDateTime serverTime =
        QDateTime::fromString(QString::fromLatin1(dateHeader), Qt::RFC2822Date);
    if (serverTime.isValid()) {
        const qint64 skew = QDateTime::currentSecsSinceEpoch() - serverTime.toSecsSinceEpoch();
        if (std::llabs(skew) > kSkewWarnSeconds) {
            hint += QStringLiteral(" (booth clock differs from the server by %1 s, limit is 60 s)")
                        .arg(skew);
        }
    }
    return hint;
}
