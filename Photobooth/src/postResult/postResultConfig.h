#ifndef POSTRESULTCONFIG_H
#define POSTRESULTCONFIG_H

#include "serverconfig.h"
#include <QString>

namespace PostResultConfig {

// ---- Server ----
inline const QString kBaseUrl = QString::fromLatin1(ServerConfig::kBaseUrl);

// ---- API Session files: multipart/form-data ----
// POST /api/Session/files  (booth HMAC; BoothId comes from the token)
//   invoiceCode : text, the invoice the session belongs to
//   files       : file part; repeat to send several files. This app sends ONE file per request.
// Accepted extensions: .jpg .jpeg .png .mp4 .mov. Max 200 files per session.
// Response 201: { "url": "...", "qrCode": "<base64 PNG>" } (same link for the whole session).
inline const QString kSessionFilesEndpoint = QStringLiteral("/api/Session/files");
inline const QString kInvoiceCodeField     = QStringLiteral("invoiceCode");
inline const QString kFilesField           = QStringLiteral("files");
inline const QString kResponseQrKey        = QStringLiteral("qrCode");
inline const QString kResponseUrlKey       = QStringLiteral("url");

// ---- Timeouts (ms) ----
inline constexpr int kImageTimeoutMs = 30000;    // Per image request
inline constexpr int kVideoTimeoutMs = 180000;   // Per video request
inline constexpr int kStallTimeoutMs = 120000;   // Max wait without progress (invoice / final image / video)

}

#endif // POSTRESULTCONFIG_H
