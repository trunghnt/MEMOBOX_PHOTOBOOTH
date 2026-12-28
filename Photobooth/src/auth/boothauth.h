#ifndef BOOTHAUTH_H
#define BOOTHAUTH_H

#include <QByteArray>
#include <QString>

// Per-request HMAC authentication of the booth against the backend.
//
// Backend contract (photobooth-backend: Application/Security/BoothCrypto.cs,
// API/Security/BoothAuthenticationHandler.cs):
//   header : Authorization: Bearer <token>
//   token  : "{boothId}.{unixSeconds}.{nonceHex}.{base64url(HMAC-SHA256(secret, "{boothId}|{unixSeconds}|{nonceHex}"))}"
//   - boothId : lower-case GUID with hyphens, no braces ("D" format)
//   - nonce   : 16 random bytes, lower-case hex (32 chars)
//   - secret  : 32 bytes issued once by the admin (POST /api/booths/{boothId}/secret)
//   - every request needs a NEW token: a nonce is accepted only once
//   - |server time - unixSeconds| must stay within 60 s, so the booth clock must be NTP-synced
//
// The object is immutable after construction, so authorizationValue() may be
// called from any thread.
class BoothAuth
{
public:
    static constexpr int kSecretSize = 32;
    static constexpr int kNonceSize = 16;

    BoothAuth(const QString &boothId, const QByteArray &secret);

    // Booth identity and secret taken from ServerConfig (hard-coded for now).
    static const BoothAuth &defaultInstance();

    bool isValid() const { return m_invalidReason.isEmpty(); }
    QString invalidReason() const { return m_invalidReason; }

    // "Bearer <fresh token>". Empty when !isValid().
    QByteArray authorizationValue() const;

    // Deterministic token builder (public so the algorithm can be checked against a fixed vector).
    QByteArray createToken(qint64 unixSeconds, const QByteArray &nonceHex) const;

    // Extra diagnostics appended to an HTTP 401 message: unusable credentials or
    // a clock that differs from the server's "Date" response header.
    // Returns an empty string for any other status.
    static QString describeFailure(int httpStatus, const QByteArray &dateHeader);

private:
    QByteArray m_boothId;   // normalised ("D" format, lower case)
    QByteArray m_secret;
    QString m_invalidReason;
};

#endif // BOOTHAUTH_H
